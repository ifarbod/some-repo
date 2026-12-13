"""Headless SonarLint run: drives sonarlint-ls.jar over stdio with a minimal LSP client.

Usage:
    python tools/sonarlint_run.py                 # every TU in the compile database
    python tools/sonarlint_run.py <file-or-dir>...

Prerequisites (see TOOLING.md): the SonarLint VS Code extension installed in
~/.vscode-insiders/extensions, a JDK, and a compilation database with Windows
paths whose standard the CFamily analyzer supports (C++23, not C++26).
"""
import json
import os
import pathlib
import queue
import subprocess
import sys
import threading
import time

HOME = os.path.expanduser("~")
EXT = os.path.join(HOME, ".vscode-insiders", "extensions", "sonarsource.sonarlint-vscode-5.7.0-win32-x64")
JAVA = os.path.join(HOME, "AppData", "Local", "Programs", "Eclipse Adoptium", "jdk-25.0.3.9-hotspot", "bin", "java.exe")
LS = os.path.join(EXT, "server", "sonarlint-ls.jar")
AN = os.path.join(EXT, "analyzers")
CFAM = os.path.join(HOME, ".vscode-insiders", "extensions", "sonarsource.sonarlint_ondemand-analyzers",
                    "sonar-cfamily-plugin", "6.78.0.96395", "sonarcfamily.jar")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DB = os.path.join(ROOT, "build", "logs", "compile_commands_sonar.json")
LOG = os.path.join(ROOT, "build", "logs", "sonarlint-ls.log")
QUIET_SECONDS = 6
FILE_TIMEOUT = 240

names = ["sonargo.jar", "sonarjava.jar", "sonarjavasymbolicexecution.jar", "sonarjs.jar", "sonarphp.jar",
         "sonarpython.jar", "sonarhtml.jar", "sonarxml.jar", "sonartext.jar", "sonariac.jar",
         "sonarlintomnisharp.jar"]
analyzers = [os.path.join(AN, n) for n in names if os.path.exists(os.path.join(AN, n))]
analyzers.append(CFAM)

proc = subprocess.Popen([JAVA, "-jar", LS, "-stdio", "-analyzers"] + analyzers,
                        stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)

logf = open(LOG, "w", encoding="utf-8")


def log(text):
    logf.write(text + "\n")
    logf.flush()


def stderr_reader():
    for line in proc.stderr:
        log("[stderr] " + line.decode("utf-8", "replace").rstrip())


threading.Thread(target=stderr_reader, daemon=True).start()
messages = queue.Queue()


def stdout_reader():
    while True:
        headers = {}
        while True:
            line = proc.stdout.readline()
            if not line:
                messages.put(None)
                return
            line = line.strip()
            if not line:
                break
            key, value = line.split(b":", 1)
            headers[key.strip().lower()] = value.strip()
        length = int(headers[b"content-length"])
        messages.put(json.loads(proc.stdout.read(length)))


threading.Thread(target=stdout_reader, daemon=True).start()


def send(msg):
    data = json.dumps(msg).encode()
    proc.stdin.write(b"Content-Length: %d\r\n\r\n" % len(data) + data)
    proc.stdin.flush()


def uri(path):
    return pathlib.Path(path).as_uri()


root_uri = uri(ROOT)
diagnostics = {}
init_done = False


def handle(msg):
    global init_done
    log("[ls] " + json.dumps(msg)[:1500])
    if "id" in msg and "method" not in msg:
        if msg["id"] == 1:
            init_done = True
        return
    method = msg.get("method")
    if "id" in msg:
        params = msg.get("params") or {}
        result = None
        if method == "workspace/configuration":
            result = []
            for item in params.get("items", []):
                if item.get("section") == "sonarlint":
                    result.append({"pathToCompileCommands": DB})
                else:
                    result.append({})
        elif method == "workspace/workspaceFolders":
            result = [{"uri": root_uri, "name": "ib"}]
        elif method == "sonarlint/isOpenInEditor":
            result = True
        elif method == "sonarlint/listFilesInFolder":
            result = {"foundFiles": []}
        elif method == "sonarlint/hasJoinedIdeLabs":
            result = False
        elif method == "sonarlint/isIgnoredByScm":
            result = False
        elif method == "sonarlint/shouldAnalyseFile":
            result = True
        send({"jsonrpc": "2.0", "id": msg["id"], "result": result})
    elif method == "textDocument/publishDiagnostics":
        params = msg["params"]
        diagnostics[params["uri"]] = params.get("diagnostics", [])


def pump(stop, timeout):
    end = time.time() + timeout
    while time.time() < end:
        try:
            msg = messages.get(timeout=0.5)
        except queue.Empty:
            if stop():
                return True
            continue
        if msg is None:
            log("[ls] stdout closed")
            return False
        handle(msg)
        if stop():
            return True
    return False


send({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {
    "processId": os.getpid(),
    "clientInfo": {"name": "ib-headless-sonarlint"},
    "rootPath": ROOT,
    "rootUri": root_uri,
    "workspaceFolders": [{"uri": root_uri, "name": "ib"}],
    "capabilities": {
        "workspace": {"configuration": True, "workspaceFolders": True},
        "window": {"workDoneProgress": True},
        "textDocument": {"publishDiagnostics": {"relatedInformation": True}},
    },
    "initializationOptions": {
        "productKey": "vscode",
        "productName": "SonarLint VSCode",
        "productVersion": "5.7.0",
        "workspaceName": "ib",
        "showVerboseLogs": True,
        "platform": "windows",
        "architecture": "x64",
        "additionalAttributes": {"vscode": {"uiKind": 1}},
        "enableNotebooks": False,
        "connections": {"sonarqube": [], "sonarcloud": []},
        "rules": {},
        "focusOnNewCode": False,
    },
}})
pump(lambda: init_done, 180)
send({"jsonrpc": "2.0", "method": "initialized", "params": {}})

# targets: explicit paths, or every TU in the compilation database
targets = []
for arg in sys.argv[1:]:
    p = os.path.abspath(arg)
    if os.path.isdir(p):
        for base, _dirs, files in os.walk(p):
            targets += [os.path.join(base, f) for f in files if f.endswith(".cpp")]
    else:
        targets.append(p)
if not targets:
    with open(DB, encoding="utf-8") as f:
        targets = sorted({os.path.normpath(os.path.join(entry.get("directory", ROOT), entry["file"]))
                          for entry in json.load(f)})
targets = sorted(set(targets))

results = {}
for idx, target in enumerate(targets, 1):
    target_uri = uri(target)
    with open(target, encoding="utf-8") as f:
        text = f.read()
    print(f"[{idx}/{len(targets)}] {target}", flush=True)
    diagnostics.pop(target_uri, None)
    send({"jsonrpc": "2.0", "method": "textDocument/didOpen", "params": {
        "textDocument": {"uri": target_uri, "languageId": "cpp", "version": 1, "text": text}}})
    last = [None]

    def stop(uri=target_uri, last=last):
        if uri in diagnostics:
            if last[0] is None:
                last[0] = time.time()
            return time.time() - last[0] > QUIET_SECONDS
        return False

    pump(stop, FILE_TIMEOUT)
    send({"jsonrpc": "2.0", "method": "textDocument/didClose", "params": {"textDocument": {"uri": target_uri}}})
    results[target] = diagnostics.get(target_uri, [])

try:
    send({"jsonrpc": "2.0", "id": 2, "method": "shutdown", "params": None})
    send({"jsonrpc": "2.0", "method": "exit", "params": None})
except Exception:
    pass
time.sleep(1)
proc.kill()

by_rule = {}
total = 0
print("\n===== RESULTS =====")
for target, diags in results.items():
    if not diags:
        continue
    print(f"\n{os.path.relpath(target, ROOT)}: {len(diags)}")
    for d in diags:
        rule = d.get("code") or ""
        line = d.get("range", {}).get("start", {}).get("line", -1) + 1
        msg = (d.get("message") or "").splitlines()[0]
        print(f"  {line}: [{rule}] {msg}")
        by_rule[rule] = by_rule.get(rule, 0) + 1
        total += 1

print("\n===== BY RULE =====")
for rule, count in sorted(by_rule.items(), key=lambda kv: -kv[1]):
    print(f"{count:5} {rule}")
print(f"{total:5} TOTAL")
