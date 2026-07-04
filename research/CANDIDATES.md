# MAK4-CANDIDATES(7)

## NAME

mak4-candidates - dependencies under replacement review and proposed tools

## DESCRIPTION

This document separates current dependencies to examine from possible replacements
and additions. Nothing listed as a candidate is selected or installed by this
review. [DEPENDENCIES.md](DEPENDENCIES.md) records dependencies retained for now,
including REA and its supporting tools, C/C++/POSIX, KDE, Git and make.
Qt and Apple-specific dependencies remain outside this review's scope.
Native menu-bar retirement remains the priority.

## CURRENT DEPENDENCIES TO REVIEW

| Dependency | Use | Requirement |
| --- | --- | --- |
| Bash | Installed `mak4`, component scripts and service orchestration | Required by current command implementation |
| Perl, Time::HiRes | Millisecond timing in `mak4`; alarm wrapper in agent loop | Current CLI timing and optional automation |
| zlib | Compressed icon-cache backups; linked with `-lz` | Runtime library, normally supplied by the platform |
| FFmpeg (`ffmpeg`) | Video thumbnails and embedded artwork beyond native preview coverage | Optional preview fallback |
| FFmpeg (`ffprobe`) | Media duration used to choose a thumbnail position | Optional; code handles absence |
| Python 3 admin helper | Installed `research/tools/admin-pass`; research-only uses are retained with REA | Review the admin helper separately from the accepted research stack |
| pkg-config interface | Qt compiler/linker flags for asset exporters; implementation is not pinned | Review current usage |
| librsvg (`rsvg-convert`) | Rasterize Oxygen SVG icons in [asset scripts](../assets/build-oxygen.sh) | Review current usage |
| rsync | Installation and hardlink snapshots; [backup script](../scripts/backup.sh) | Review current usage |
| gzip/gunzip | Read compressed SVG source artwork | Review current usage |
| shasum / Digest::SHA | Build receipts, content identity and evidence validation | Review current usage |
| Unix text/file/process utilities | `awk`, `sed`, `grep`, `sort`, `cut`, `tr`, `head`, `tail`, `wc`, `find`, `xargs`, `cat`, `cp`, `mv`, `rm`, `ln`, `mkdir`, `rmdir`, `chmod`, `mktemp`, `touch`, `ls`, `du`, `date`, `sleep`, `dirname`, `basename`, `uname`, `ps`, `pgrep`, `kill`; scripts use host implementations | Review current usage |
| Codex CLI and Claude CLI | Optional unattended [agent script](../scripts/agents.sh), with external accounts/services | Review current usage |

Python research wrappers are retained with REA; the installed admin helper is
listed separately because it is not solely a research dependency. Codex and
Claude are optional automation tools, separate from the REA backend.
See [preview.hpp](../src/preview.hpp), [iconcache.hpp](../src/iconcache.hpp),
[mak4](../mak4), [installer](../scripts/install.sh), and
[backup script](../scripts/backup.sh).

Transitive dependencies of FFmpeg and librsvg vary by installation and have not
been fully audited. Host-provided portable tools are listed by upstream name;
listing them does not imply a separate installation.

## APPLICABLE CANDIDATES

These retain the applicable entries from the
[suckless other-projects list](https://suckless.org/other_projects/).
Desktop/network/input tools, personal workflow applications, mail/chat/music/
flashcards and presentation/web frameworks are outside this consideration.

| Candidate | Applicability and current limit |
| --- | --- |
| [gendoc](https://bztsrc.gitlab.io/gendoc/) | C tool for an optional self-contained HTML research reference. Check existing Markdown tables, links and code blocks. Does not generate the authoritative roff manual in its C implementation. |
| [smu](https://github.com/Gottox/smu), [Markdown fork](https://github.com/karlb/smu/) | Alternative small HTML renderer; verify document syntax coverage. Select one renderer if needed. |
| [Kelp](https://kelp.sourceforge.net/tutor.html) | Named annotations for external disassembly/decompiled source; maintain UUID/address/evidence links. Requires index regeneration. |
| [ired](https://github.com/radare/ired) | Optional binary byte inspection; does not replace decompilation, ABI recovery or live debugging. |
| [librarian](https://github.com/maandree/librarian) | Candidate flag-query tool; incompatible metadata makes it unsuitable as a direct pkg-config replacement. Upstream points to Codeberg. |
| [bus](https://github.com/maandree/bus) | IPC reference only. Synchronous broadcast can block on listeners; unsuitable for panel input/animation paths. |
| [SSFN](https://gitlab.com/bztsrc/scalable-font2) | Standalone font renderer; converted font format and unproved native text parity prevent adopting it for the panel. |
| [spp](https://github.com/trufae/spp) | Template preprocessor if an actual shared-source generation need arises; none identified. |
| [alt](https://github.com/radare/alt) | Language/AST experiment; no established need in native contract analysis. |
| [dietline](https://github.com/radare/radare2/blob/master/libr/cons/dietline.c), srw (see suckless catalog) | Relevant only to a future interactive research CLI; current tools are command-oriented. |
| [bug](https://vicerveza.homeunix.net/~viric/soft/bug/) | Task tracking overlap; retain PANEL_CHECKLIST.md as the authoritative remaining-work list. Upstream was unavailable during review. |
| [ptar](https://github.com/lpsantil/ptar), [sltar](https://github.com/Gottox/sltar) | Archive tools do not replace rsync snapshot/install semantics; sltar disclaims production use. |
| [slpm](https://github.com/radare/slpm) | No verified replacement for pinned Homebrew research packages on macOS arm64. |
| [sup](https://oldgit.suckless.org/sup/) | No established replacement for current reversible macOS elevation/session contracts. |
| [tiv](https://github.com/radare/tiv) | Optional terminal image inspection; its GDK-based viewer adds dependencies and does not establish visual correctness. |
| [Lopsub, via maan](https://people.tuebingen.mpg.de/maan/lopsub/) | Generate C option parsing and roff documentation from one specification. Candidate for growing native CLIs; needs linked library and macOS validation. |
| [DSS, via maan](https://people.tuebingen.mpg.de/maan/dss/) | Snapshot/retention reference using rsync link-dest. Does not establish parity with Git bundles, immutable directories or optional research snapshots. |

## SUCKLESS SKILL CANDIDATES

The installed suckless skill catalogs these additional relevant libraries and
documentation tools. They are not currently mak4 dependencies.

| Repository / project | Possible use and admission limit |
| --- | --- |
| [libgrapheme](https://git.suckless.org/libgrapheme/) | Unicode segmentation/case handling for C text code. Skill records failed line-break conformance tests on macOS arm64 for 3.0.0 and rejects installation; do not treat as admitted. |
| [libdither](https://github.com/robertkist/libdither) | Image dithering if an explicit asset requirement needs it. Skill records a pinned build/smoke pass, not comprehensive correctness or an existing need. |
| [werc / wman](https://werc.cat-v.org/) | Optional man-page web publishing. Adds a Plan 9 command environment and CGI server; greater operational cost than local generated HTML. |
| [plan9port](https://github.com/9fans/plan9port), [9base](https://git.suckless.org/9base/) | Supporting tools only if werc/wman is selected. Skill leaves stable 9base arm64 admission unverified. |

Skill recipes and admission evidence live outside this checkout at
`/Users/a1/.codex/skills/suckless/references/libraries.md` and
`/Users/a1/.codex/skills/suckless/references/dependencies.md`. Other cataloged
web applications do not serve this project's current documentation/code needs.
No candidate is selected solely because it is listed by suckless.

## SEE ALSO

[Retained dependencies](DEPENDENCIES.md), [implementation map](NOTES.md),
[research index](README.md), [retirement checklist](../PANEL_CHECKLIST.md).
