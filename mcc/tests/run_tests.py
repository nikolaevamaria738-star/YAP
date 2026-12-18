#!/usr/bin/env python3
"""Автоматические тесты компилятора mcc.

tests/ok/*.mc       - корректные программы; stdout сравнивается с *.out, код 0
tests/err/*.mc      - программы с ошибками; компиляция должна завершиться с
                      кодом 1, а stderr - содержать строку из *.err
tests/runtime/*.mc  - программы, падающие при выполнении (код 1); stdout
                      сравнивается с *.out, stderr содержит строку из *.err
"""
import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
MCC = ROOT / "mcc"
TESTS = ROOT / "tests"


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True,
                          encoding="utf-8", timeout=20, **kw)


def build_exe(src, tmp):
    """mcc -> nasm -> ld. Возвращает (путь к exe, None) или (None, ошибка)."""
    asm, obj, exe = tmp / "p.asm", tmp / "p.o", tmp / "p"
    r = run([str(MCC), "-o", str(asm), str(src)])
    if r.returncode != 0:
        return None, f"mcc: код {r.returncode}\n{r.stderr}"
    r = run(["nasm", "-f", "elf64", "-o", str(obj), str(asm)])
    if r.returncode != 0:
        return None, f"nasm:\n{r.stderr}"
    r = run(["ld", "-o", str(exe), str(obj)])
    if r.returncode != 0:
        return None, f"ld:\n{r.stderr}"
    return exe, None


def expect_text(path):
    return path.read_text(encoding="utf-8")


def test_ok(src, tmp):
    exe, err = build_exe(src, tmp)
    if err:
        return err
    r = run([str(exe)])
    want = expect_text(src.with_suffix(".out"))
    if r.returncode != 0:
        return f"код возврата {r.returncode}, ожидался 0"
    if r.stdout != want:
        return f"вывод не совпал\n--- ожидалось:\n{want}--- получено:\n{r.stdout}"
    return None


def test_err(src, tmp):
    r = run([str(MCC), "-o", str(tmp / "p.asm"), str(src)])
    want = expect_text(src.with_suffix(".err")).strip()
    if r.returncode != 1:
        return f"код возврата mcc {r.returncode}, ожидался 1"
    if want not in r.stderr:
        return f"в сообщении нет '{want}':\n{r.stderr}"
    if r.stdout:
        return f"компилятор написал в stdout: {r.stdout!r}"
    if (tmp / "p.asm").exists():
        return "при ошибке не должен создаваться asm-файл"
    return None


def test_runtime(src, tmp):
    exe, err = build_exe(src, tmp)
    if err:
        return err
    r = run([str(exe)])
    want_err = expect_text(src.with_suffix(".err")).strip()
    want_out = expect_text(src.with_suffix(".out"))
    if r.returncode != 1:
        return f"код возврата {r.returncode}, ожидался 1"
    if r.stdout != want_out:
        return f"stdout: {r.stdout!r}, ожидалось {want_out!r}"
    if want_err not in r.stderr:
        return f"в stderr нет '{want_err}': {r.stderr!r}"
    return None


def main():
    for tool in ("nasm", "ld"):
        if shutil.which(tool) is None:
            print(f"Не найден '{tool}'. Установите: sudo apt install nasm binutils")
            return 2
    if not MCC.exists():
        print("Сначала соберите компилятор: make")
        return 2

    groups = [("ok", test_ok), ("err", test_err), ("runtime", test_runtime)]
    total = failed = 0
    for name, fn in groups:
        for src in sorted((TESTS / name).glob("*.mc")):
            total += 1
            with tempfile.TemporaryDirectory() as d:
                msg = fn(src, pathlib.Path(d))
            if msg is None:
                print(f"  ok    {name}/{src.stem}")
            else:
                failed += 1
                print(f"  FAIL  {name}/{src.stem}\n{msg}")
    print(f"\nВсего: {total}, успешно: {total - failed}, провалено: {failed}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
