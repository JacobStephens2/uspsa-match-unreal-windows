"""Add the site's top bar to Unreal's web page: a way back, and a sound switch.

The page itself is Epic's, so it stays out of this repository. This writes the
changed copy to Build/Wasm/Template, where Unreal looks for a project's own.
"""
import pathlib
import sys

engine, project = map(pathlib.Path, sys.argv[1:3])
page = (engine / "Platforms/Wasm/Build/Template/index.html").read_text()

STYLE = """
:root{--bar:56px}
#site{position:fixed;inset:0 0 auto;height:var(--bar);z-index:6;display:flex;justify-content:space-between;align-items:center;padding:0 12px;box-sizing:border-box;background:#23262b}
#site>*{font:600 15px/1 system-ui,sans-serif;color:#f4efe6;text-decoration:none;padding:11px 14px;border:1px solid #f4efe655;border-radius:6px;background:#15171a;cursor:pointer}
#site>:hover{border-color:#ff9a3d}
#site>:focus-visible{outline:3px solid #ff9a3d;outline-offset:2px}
body{background:#23262b}
canvas{position:fixed;left:0;top:var(--bar);height:calc(100dvh - var(--bar))}
#cover{top:var(--bar)}
#corner{top:calc(var(--bar) + 16px)}
#steps{display:none}
#desk{display:none}
@media (hover:none) and (pointer:coarse){#desk{position:fixed;inset:var(--bar) 0 0;z-index:6;margin:0;padding:24px;display:grid;place-items:center;text-align:center;background:#23262b;color:#f4efe6;font:600 17px/1.5 system-ui,sans-serif}}
.bar>div{background:#ff9a3d}
"""

SOUND = """<script>
// The game has no volume control, so this page switches its sound off by never letting its audio start.
const site = { sound: true, contexts: [] };
try { site.sound = localStorage.getItem('range-sound') !== 'off'; } catch (e) { /* no storage */ }
const startAudio = AudioContext.prototype.resume;
AudioContext.prototype.resume = function () { return site.sound ? startAudio.call(this) : Promise.resolve(); };
window.AudioContext = class extends AudioContext {
  constructor(...options) { super(...options); site.contexts.push(this); if (!site.sound) this.suspend(); }
};
</script>
"""

BAR = """<nav id="site"><a href="../">All versions</a><button id="sound" type="button"></button></nav>
<p id="desk">This version needs a mouse and a keyboard. The Bevy and Unity versions also play on a phone.</p>
<script>
(() => {
  const button = document.getElementById('sound');
  const label = () => { button.textContent = site.sound ? 'Sound on' : 'Sound off'; button.setAttribute('aria-pressed', site.sound); };
  button.onclick = () => {
    site.sound = !site.sound;
    try { localStorage.setItem('range-sound', site.sound ? 'on' : 'off'); } catch (e) { /* no storage */ }
    for (const context of site.contexts) site.sound ? context.resume() : context.suspend();
    label();
    document.getElementById('canvas').focus();
  };
  label();
  addEventListener('contextmenu', event => event.preventDefault()); // the right button aims
  // A phone gets the message above instead of the game, so it shouldn't download the game either.
  if (matchMedia('(hover:none) and (pointer:coarse)').matches) window.stop();
})();
</script>
"""


def replace(old, new):
    """Change something that has to be in Unreal's page exactly once."""
    global page
    if page.count(old) != 1:
        sys.exit(f"Unreal's web page has changed: it has {old!r} {page.count(old)} times")
    page = page.replace(old, new)


replace("</style>", STYLE + "</style>")
replace('<body><canvas id="canvas"', "<body>" + BAR + '<canvas id="canvas"')
# The page has its own message for phones, so it shouldn't ask the player to turn theirs.
replace("<!--UE_HEAD_INJECT-->\n", '<meta name="ue-orientation" content="any">\n' + SOUND + "<!--UE_HEAD_INJECT-->\n")

# The other versions use the mouse speed set on the computer, so this one should too.
replace("requestPointerLock({ unadjustedMovement: true })", "requestPointerLock()")

target = project / "Build/Wasm/Template/index.html"
target.parent.mkdir(parents=True, exist_ok=True)
target.write_text(page)
