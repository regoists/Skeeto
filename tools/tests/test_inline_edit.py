"""Exercise the real Unicode search edit on a private Windows desktop."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from run_native_fixture import FIXTURES
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp


def main():
    host = (CORE / "bus/skeeto_client_runtime.cpp").read_text(encoding="utf-8-sig")
    worker = block(host, r"^static DWORD WINAPI MainThread\(")
    dll = block(host, r"^BOOL APIENTRY ClientRuntimeDllMain\(")
    stop = worker.index("MainUiServicesShutdown();")
    assert worker.index("MenuDiscoveryCancelInput();") < stop < worker.index("skedit::Shutdown();")
    assert "skedit::" not in dll and "MainUiServicesShutdown" not in dll

    extra, flags, libs, link_flags = FIXTURES["mainui_services"]
    with TemporaryDirectory(prefix="skeeto-inline-edit-") as work:
        exe = Path(work) / "inline_edit.exe"
        compile_cpp([Path(__file__).with_suffix(".cpp"), CORE / "platform/skeeto_inline_edit.cpp",
                     CORE / "platform/skeeto_inline_edit_paint.cpp", *extra],
                    exe, flags=(*CPP17, "/MT", "/DNOMINMAX", *flags), includes=[CORE],
                    libs=[*libs, "imm32.lib", "comctl32.lib"], link_flags=link_flags)
        (Path(work) / "left4dead2").mkdir()
        check_fixture(exe, work, timeout=12)


if __name__ == "__main__":
    main()
