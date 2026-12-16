// PS5 Relapse Autoloader: orchestrator.
//
// 1. Probe 127.0.0.1:9021 for an ELF loader that is already running.
// 2. Probe uid 0: skip everything when the process is already jailbroken.
// 3. Start every download at the same time (exploit, autoload, payload ELF).
// 4. Run the exploit, then stream the payload ELF to elfldr.

const NR = {
  SOCKET: 0x61,
  CONNECT: 0x62,
  CLOSE: 6,
  GETUID: 24,
};

function failed(val) {
  return (val.low | 0) === -1;
}

async function isElfldrRunning(api) {
  let fd = -1;
  try {
    const addr = api.p.malloc(16, 1);
    // sockaddr_in: length 16, AF_INET (2), port 9021 (0x233d), 127.0.0.1
    [16, 2, 0x23, 0x3d, 127, 0, 0, 1].forEach((v, i) => api.p.write1(addr.add32(i), v));
    for (let i = 8; i < 16; i++) api.p.write1(addr.add32(i), 0);

    const socket = await api.chain.syscall(NR.SOCKET, 2, 1, 0);
    if (failed(socket)) return false;
    fd = socket.low | 0;

    const connected = await api.chain.syscall(NR.CONNECT, fd, addr, 16);
    return (connected.low | 0) === 0;
  } catch {
    return false;
  } finally {
    if (fd >= 0) {
      try { await api.chain.syscall(NR.CLOSE, fd); } catch {}
    }
  }
}

async function isJailbroken(api) {
  try {
    const uid = await api.chain.syscall(NR.GETUID);
    return (uid.low | 0) === 0;
  } catch {
    return false;
  }
}

function selectExploit() {
  return {
    file: "payloads/relapse.js",
    fallback: "relapse.js",
    args: [],
    reason: "Wobkot Relapse",
  };
}

async function fetchText(primary, fallback) {
  try {
    const res = await fetch(primary);
    if (res.ok) return await res.text();
  } catch (e) {}
  if (fallback) {
    const res2 = await fetch(fallback);
    if (res2.ok) return await res2.text();
  }
  throw new Error("Could not load " + primary);
}

function fetchBytes(name) {
  return fetch(name)
    .then((res) => (res.ok ? res.arrayBuffer() : null))
    .catch(() => null);
}

// The console app only serves this page and the payload. Ask it to stop once
// the exploit has run, so the ELF does not stay in memory until a reboot.
// Cross-origin when the page comes from the PC host, so failures are ignored;
// the server also exits on its own after WKAL_IDLE_EXIT_SECONDS without a request.
function stopInstaller() {
  try {
    const request = fetch("http://127.0.0.1:" + (typeof WKALI_PORT === "number" ? WKALI_PORT : 18181) + "/exit");
    if (request && typeof request.catch === "function") request.catch(() => {});
  } catch (e) {}
}

// The PS5 browser closes its card on window.close() while the page has a
// single history entry (seen on 13.60). WebKit refuses it once the history is
// longer, so a refusal only leaves the page open; the native close_card.elf
// fallback then asks the home screen to come back on its own.
function closePage() {
  // WebKit performs the close after the current task, so ask repeatedly over a
  // short window instead of once. This also covers the case where the exploit
  // defers the main-thread timer. Calls after the card is gone are no-ops.
  [0, 200, 500, 1000, 2000].forEach(function (delay) {
    setTimeout(function () { try { window.close(); } catch (e) {} }, delay);
  });
}

// Idempotent, so it is safe to call more than once.
function stopPage() {
  stopInstaller();
  closePage();
}

// Race a promise against a deadline so a slow close-card dispatch can never
// delay the page close. The losing side keeps running in the background.
function withTimeout(promise, ms) {
  let timer = null;
  return Promise.race([
    Promise.resolve(promise),
    new Promise(function (resolve) {
      timer = setTimeout(function () { resolve({ timedOut: true }); }, ms);
    }),
  ]).finally(function () { if (timer) clearTimeout(timer); });
}

return async function (api) {
  try {
    if (await isElfldrRunning(api)) {
      await api.log("[+] ELF loader is already active on 127.0.0.1:9021. Nothing to do.", "success");
      return;
    }

    if (await isJailbroken(api)) {
      await api.log("[+] Process is already jailbroken (uid 0). Nothing to do.", "success");
      return;
    }

    const choice = selectExploit();
    const elfName = (api && api.args && api.args[0]) || "autoload.elf";

    // One round trip: all assets download in parallel before the kernel exploit.
    const [exploitCode, autoloadCode, elfBytes, closeBytes] = await Promise.all([
      fetchText(choice.file, choice.fallback),
      fetchText("payloads/autoload.js", "autoload.js"),
      fetchBytes(elfName),
      fetchBytes("close_card.elf"),
    ]);

    const exploitResult = await api.executePayload(exploitCode, choice.args || []);
    if (exploitResult && exploitResult.failed)
      throw new Error(choice.file + " failed; refusing to send the ELF payload");

    await api.executePayload(autoloadCode, [elfName, elfBytes]);

    // HyperHEN is fully handed to elfldr at this point (elfldr spawns it before
    // returning from the connection). Ask the browser to close the card right
    // away, while the native helper below races it. Do NOT gate window.close()
    // behind that dispatch: if elfldr is slow to accept a second ELF, the close
    // would be delayed by its whole retry window (10 s+), and in the app-launch
    // scenario there is no installer process left to fall back on.
    stopPage();

    // Close the browser card even when WebKit refuses window.close(): send a
    // small ELF to elfldr that asks the home screen to come back. Older cached
    // pages that do not carry close_card.elf cannot use this fallback.
    if (!closeBytes) {
      await api.log("[!] close_card.elf is missing; native browser-card close was skipped.", "warning");
    } else {
      let closeResult = null;
      let closeError = null;
      try {
        closeResult = await withTimeout(api.executePayload(autoloadCode, ["close_card.elf", closeBytes]), 5000);
      } catch (e) {
        closeError = e;
      }

      if (closeError || (closeResult && closeResult.failed)) {
        const reason = closeError
          ? (closeError.message || String(closeError))
          : (closeResult && closeResult.timedOut)
            ? "dispatch timed out"
            : "executePayload reported failure";
        await api.log("[!] close_card.elf dispatch failed: " + reason + ". Retrying once.", "warning");

        try {
          const retryResult = await withTimeout(api.executePayload(autoloadCode, ["close_card.elf", closeBytes]), 5000);
          if (retryResult && retryResult.failed) {
            await api.log("[!] close_card.elf retry also failed; the browser card may remain open.", "error");
          }
        } catch (retryError) {
          await api.log("[!] close_card.elf retry failed: " +
            (retryError.message || String(retryError)), "error");
        }
      } else {
        await api.log("[+] close_card.elf dispatched successfully.", "success");
      }
    }
  } finally {
    stopPage();
  }
};
