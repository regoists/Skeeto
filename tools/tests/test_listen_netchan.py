"""Run the production x86 channel adapter and Paint sampler against a synthetic client."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import CORE, locate
from test_support.harness import CPP17, check_fixture, compile_cpp, require_block, write_cpp


def main():
    listen = locate("skeeto_listen_local.cpp")
    policy = "\n".join(require_block(listen, rf"^(?:static )?(?:bool|float) {name}\(")
                       for name in ("ListenAddrIsStrictLoopback", "ListenAddrIsLoopback",
                                    "ListenAddrLooksRemote", "ListenAddrRecognized", "ListenChanLatency"))
    with TemporaryDirectory(prefix="skeeto-nc-") as tmp:
        folder = Path(tmp)
        write_cpp(folder / "listen_policy.inl", policy)
        exe = folder / "fixture.exe"
        compile_cpp([Path(__file__).with_suffix(".cpp").resolve(), locate("skeeto_network_channel.cpp")],
                    exe, flags=("/O2", "/MT", *CPP17), includes=[CORE, folder])
        check_fixture(exe)


if __name__ == "__main__":
    main()
