"""Build và test mọi code trong repo (trừ phần cần board). Chạy: python tools/check_labs.py

Bước thiếu công cụ được báo SKIP; có bước FAIL thì thoát mã 1.
--no-skip (dùng trong CI): bước SKIP cũng làm thoát mã 1.
"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"
M00 = ROOT / "labs" / "module-00"
results = []


def step(name, needs, *commands, env=None):
    missing = [t for t in needs if not shutil.which(t)]
    if missing:
        results.append(("SKIP", f"{name} (thieu {', '.join(missing)})"))
        return
    print(f"== {name}", flush=True)
    ok = all(
        subprocess.run([str(c) for c in cmd], env={**os.environ, **(env or {})}).returncode == 0
        for cmd in commands
    )
    results.append(("PASS" if ok else "FAIL", name))


def host_tests(name, src):
    out = BUILD / name
    step(name, ["cmake", "ninja", "gcc"],
         ["cmake", "-S", src, "-B", out, "-G", "Ninja", "-DCMAKE_C_COMPILER=gcc"],
         ["cmake", "--build", out],
         ["ctest", "--test-dir", out, "--output-on-failure", "--no-tests=error"])


host_tests("starter-host-test", ROOT / "starter" / "host-test")
host_tests("lab-00-4-reference", M00 / "reference" / "lab-00-4")
step("size-report-tests", [],
     [sys.executable, M00 / "tools" / "test_size_report.py"],
     env={"SIZE_REPORT_DIR": str(M00 / "reference" / "tools")})
for cfg in ("Debug", "Release"):
    out = BUILD / f"blink-{cfg}"
    step(f"blink-{cfg}", ["cmake", "ninja", "arm-none-eabi-gcc"],
         ["cmake", "-S", M00 / "blink", "-B", out, "-G", "Ninja", f"-DCMAKE_BUILD_TYPE={cfg}",
          f"-DCMAKE_TOOLCHAIN_FILE={(ROOT / 'starter/cmake/arm-none-eabi.cmake').as_posix()}"],
         ["cmake", "--build", out],
         [sys.executable, M00 / "reference" / "tools" / "size_report.py", out / "blink.elf", "--top", "5"])

LABS = ROOT / "labs"
host_tests("labs-host-tests", LABS)
step("labs-strict-analyzer", ["cmake", "ninja", "gcc"],
     ["cmake", "-S", LABS, "-B", BUILD / "labs-strict", "-G", "Ninja", "-DCMAKE_C_COMPILER=gcc", "-DLABS_STRICT=ON"],
     ["cmake", "--build", BUILD / "labs-strict"],
     ["ctest", "--test-dir", BUILD / "labs-strict", "--no-tests=error"])
M01 = LABS / "module-01"
step("m01-python-specs", [],
     [sys.executable, M01 / "spec" / "python" / "test_timer_cfg.py"],
     [sys.executable, M01 / "spec" / "python" / "test_alias_enob.py"],
     env={"M01_TOOLS_DIR": str(M01 / "reference" / "tools")})

M03 = LABS / "module-03"
step("m03-python-specs", [],
     *[[sys.executable, M03 / "spec" / "python" / f"test_{n}.py"] for n in ("calc", "logic_decode", "bounce")],
     env={"M03_TOOLS_DIR": str(M03 / "reference" / "tools")})

M04 = LABS / "module-04"
step("m04-python-specs", [],
     *[[sys.executable, M04 / "spec" / "python" / f"test_{n}.py"] for n in ("sensors", "adc_analysis")],
     env={"M04_TOOLS_DIR": str(M04 / "reference" / "tools")})

step("canopen-sdo-sim", [],
     [sys.executable, ROOT / "tools" / "canopen_sdo_sim.py"])

print("\nKet qua:")
for status, name in results:
    print(f"  {status}  {name}")
    if os.environ.get("GITHUB_ACTIONS") and status != "PASS":
        print(f"::error::{status} {name}")   # hien thanh annotation tren trang run
bad = {"FAIL", "SKIP"} if "--no-skip" in sys.argv else {"FAIL"}
sys.exit(any(s in bad for s, _ in results))
