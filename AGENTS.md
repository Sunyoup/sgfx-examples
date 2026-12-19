# sgfx-examples for coding agents

To build an application with ShapoGFX for a board:

1. Clone https://github.com/shapoco/shapo-gfx and set `SHAPOGFX_PATH` to it. Read its
   `AGENTS.md`: what the library does and does not do, and where its documentation is.
2. Copy the starter of the board from `starter/` (the table in [README.md](README.md))
   to a new directory outside this repository. A starter does not depend on anything
   else here. Leave build outputs behind if the clone has been built (they hold
   absolute paths and hundreds of megabytes):

   ```sh
   rsync -a --exclude-from=starter/m5corep4x/.gitignore starter/m5corep4x/ ~/my-app/

   (each starter has such a `.gitignore`)
   ```
3. Read the `AGENTS.md` of the copy and follow its loop: write `app/`, look at the
   picture with `./preview.sh`, then build for the board.

If the board has no starter, take the nearest one (same SDK, same kind of panel) as
the model, keep its `app/` and `host/`, and rewrite its board component; see "Porting"
in ShapoGFX's `AGENTS.md`.

`demo/` holds the library's demos: larger applications behind the same `app.hpp`
interface, each with board projects (`demo/<name>/<board>/`) that reuse a starter's
board layer in place. Read them to see how a scene is built, how the optional hooks of
`app.hpp` (commands, stream rendering, building a frame while the previous one is
drawn) are used, and what board-specific tuning looks like. They are not a base for a
new project: a demo project does not stand alone.

`example/` holds finished applications. They are older than the starters and laid
out differently; use them to see what a rig looks like, not as a base for a new
project.

To change this repository itself, follow [CLAUDE.md](CLAUDE.md). The files that are
identical in every starter and demo are edited in `starter/common/` and copied with
`starter/sync.sh`. After a change of the library's API, or of anything shared, build
everything that does not need a board with `./check.sh` (previews of all starters and
demos, and the web builds when Emscripten is installed).
