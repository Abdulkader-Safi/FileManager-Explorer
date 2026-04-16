# SafiFiles — Feature Status

A living checklist of every feature in the original spec, marked done / broken / missing.

---

## ✅ Working

### Foundation

- [x] SDL3 window + microui rendering pipeline
- [x] stb_truetype font + glyph atlas (with proper baseline alignment)
- [x] Light / Dark theme + Cmd+J toggle + macOS auto-detect
- [x] 200ms color lerp animation between themes
- [x] `.clangd` / Zed integration via `compile_commands.json`
- [x] Config persistence at `~/.config/safifiles/config.json`

### Navigation

- [x] Sidebar (Favorites + Devices sections, click to navigate)
- [x] Tab bar (Cmd+T new, Cmd+W close, click to switch)
- [x] Breadcrumb (clickable segments with `>` separators)
- [x] Back / Forward / Up shortcuts (Cmd+[, Cmd+], Cmd+↑)
- [x] Per-tab navigation history stack

### File browser

- [x] List view with row icons, hover, selection, scrolling
- [x] Grid view with thumbnails + filename labels
- [x] List ↔ Grid toggle (icons next to search bar)
- [x] Vector folder / file / video / audio / archive / code / pdf icons
- [x] Real PNG/JPG/GIF/WebP/HEIC thumbnails (stb_image, LRU cache 64 textures)
- [x] Sort by name / size / date (column header click)
- [x] Toggle hidden files (Cmd+Shift+.)
- [x] Status bar (item count + selected + free space)
- [x] FSEvents auto-refresh on directory changes
- [x] Move-to-Trash via NSFileManager (Cmd+⌫)
- [x] Open file with default app (NSWorkspace / `open`)

---

## 🐛 Implemented but broken

- [ ] **Search input doesn't accept text** — microui textbox needs `mu_set_focus()` on click
- [ ] **Right-click menu doesn't appear** — tracking `cm->visible` myself but never calling `mu_open_popup()`
- [ ] **Inline F2 rename** — only sets state, textbox path was lost during direct-draw refactor
- [ ] **Directory listing is slow** — `fs_list_dir` does synchronous `stat()` per file on UI thread; no caching across navigations

---

## ❌ Phase 1 — Core file ops still missing

- [ ] Drag and drop within app, between panes, to/from Finder
- [ ] Multi-select (Shift-click range, Cmd-click toggle, marquee in grid)
- [ ] Cut / Copy / Paste (Cmd+C / Cmd+X / Cmd+V wired to NSPasteboard)
- [ ] Duplicate (with " copy" suffix)
- [ ] New File / New Folder (menu items exist, not wired)
- [ ] Conflict resolution dialog (skip / overwrite / rename / overwrite-if-newer)
- [ ] Visible operation progress UI (queue exists, no progress bar shown)
- [ ] Undo / Redo stack (Cmd+Z)
- [ ] Dual-pane mode (Cmd+D)
- [ ] "Go to folder" path popup (Cmd+G)
- [ ] Quick jump type-ahead
- [ ] Recent locations menu
- [ ] Bookmarks: drag-to-reorder favorites
- [ ] Column resize (drag column dividers)
- [ ] Filter by extension / size / date (only name search currently)
- [ ] Group by kind / date / size
- [ ] Calculate folder sizes (on demand or background)

---

## ❌ Phase 2 — View modes & preview

- [ ] Column view (Miller columns)
- [ ] Detail view (list + sidebar info)
- [ ] Compact view (high-density)
- [ ] Grid icon size adjustment (S / M / L / XL)
- [ ] Quick Look modal (Spacebar)
- [ ] Preview panel sidebar (text / code / markdown / PDF / hex / font preview)
- [ ] Image preview with zoom + pan
- [ ] Syntax highlighting for code files
- [ ] Markdown rendering
- [ ] PDF page-by-page preview
- [ ] Hex view for binaries
- [ ] File info / Get Info dialog (size, perms, dates, xattrs, Spotlight metadata)

---

## ❌ Phase 3 — SSH / SFTP (none implemented; stubs only)

- [ ] `~/.ssh/config` parser (Host, HostName, User, Port, IdentityFile, ProxyJump, ProxyCommand, ForwardAgent)
- [ ] libssh connection manager (libssh is linked but unused)
- [ ] SSH sidebar section listing parsed hosts
- [ ] Key-based auth (id_ed25519, id_rsa, agent, passphrase prompt)
- [ ] Keychain integration for passphrases (`security` CLI)
- [ ] SSH agent forwarding (`SSH_AUTH_SOCK`)
- [ ] Quick-connect dialog (manual host/port/user/key)
- [ ] Connection status indicator (green/yellow/red dot per tab)
- [ ] Auto-reconnect with exponential backoff
- [ ] Multiple simultaneous SSH connections
- [ ] SFTP browsing (`sftp_opendir` / `sftp_readdir` / `sftp_stat`)
- [ ] All view modes work over SFTP
- [ ] Remote file ops (copy / move / delete / rename / chmod via SFTP)
- [ ] Cross-transfer (drag local ↔ remote, remote ↔ remote)
- [ ] Remote file editing (auto-upload on save)
- [ ] Symlink handling on remote
- [ ] Remote search via `find` / `grep` over SSH channel
- [ ] Remote folder sizes via `du -sh`

---

## ❌ Phase 4 — Terminal emulator

- [ ] Local terminal via `forkpty()`
- [ ] SSH terminal via `ssh_channel`
- [ ] VT100 / xterm escape sequence parser
- [ ] 16 + 256 + truecolor support, bold, underline, alternate screen
- [ ] Mouse reporting (vim, htop, tmux)
- [ ] Click-and-drag text selection
- [ ] Cmd+F search in scrollback
- [ ] Visual bell (flash, no audio)
- [ ] Resize → SIGWINCH / `ssh_channel_change_pty_size`
- [ ] Multiple terminal tabs
- [ ] Terminal split panel (bottom / side / tab)
- [ ] Configurable scrollback buffer (default 10k lines)
- [ ] Separate monospace font config (SF Mono / Menlo)
- [ ] Cmd+` toggle
- [ ] cd terminal to current pane directory

---

## ❌ Phase 5 — Archives & polish

### Archives (libarchive linked but unused)

- [ ] Browse zip / tar / tar.gz / tar.bz2 / tar.xz / 7z / rar as virtual dirs
- [ ] Extract here / extract to folder / extract selected
- [ ] Compress selection to zip / tar.gz
- [ ] Preview files inside archives without extracting

### Power-user features

- [ ] Command palette (Cmd+Shift+P)
- [ ] Keyboard shortcut customization UI
- [ ] Batch rename (regex / sequential numbering / find-replace / date patterns)
- [ ] File hashing (MD5 / SHA256)
- [ ] Symlink creation
- [ ] Extended attributes / xattrs viewer & editor
- [ ] "Open With" submenu via Launch Services
- [ ] Disk usage treemap visualization
- [ ] Custom themes loaded from JSON

### Disk / volumes

- [ ] Volume info (total / used / free with usage bar in sidebar)
- [ ] Eject button on external volumes
- [ ] Mount / unmount network volumes

---

## ❌ macOS native polish

- [ ] Real macOS menu bar (File / Edit / View / Go / Window menus)
- [ ] Native About window
- [ ] Native Preferences window (theme / font / shortcuts / behavior)
- [ ] Native NSOpenPanel / NSSavePanel for dialogs
- [ ] Application bundle (`SafiFiles.app` with Info.plist, icon, code signing)
- [ ] Spotlight integration (`mdfind` for indexed search)
- [ ] Sandbox entitlements
- [ ] Dock badge for active operations
- [ ] Notification when long-running ops complete

---

## ⚡ Performance targets (from spec) — current status

| Target                                  | Status                                        |
| --------------------------------------- | --------------------------------------------- |
| Startup < 500ms to first paint          | Likely OK (need to measure)                   |
| Directory listing < 100ms for 10k files | ❌ Slow — synchronous stat per file, no cache |
| 60fps smooth scroll on huge dirs        | ✅ Virtual scroll renders only visible rows   |
| File ops on background threads          | ✅ pthread workers in `file_ops.c`            |
| < 100MB base memory                     | ❌ Not measured                               |
| SFTP listing TTL cache (default 5s)     | ❌ No SFTP yet                                |
| Incremental search results              | ❌ Full filter on every query change          |

---

## 🚀 Recommended next sessions (priority order)

1. **Fix the 4 broken-but-implemented items** (search, context menu, F2 rename, directory caching)
2. **Multi-select + Cut/Copy/Paste + New Folder + visible op progress** — completes core file management
3. **SSH/SFTP** — the big differentiating feature
4. **Terminal emulator**
5. **Quick Look + Preview panel**
6. **Command palette + batch rename + archives + polish** — ongoing
