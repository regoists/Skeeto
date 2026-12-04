from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src/skeeto/core/skeeto_client_runtime.cpp"
t = p.read_text(encoding="utf-8")
marker = "// Phase F-extra wave 5: combat hit/kill feedback runtime (ex bus)."
if marker in t:
    start = t.rindex("\n\n\n", 0, t.index(marker))
    end = t.index("// Corpse filter for gun-hit.")
    p.write_text(t[:start] + "\n\n" + t[end:], encoding="utf-8")
    print("removed duplicate hf spill from bus")
else:
    print("no duplicate marker")