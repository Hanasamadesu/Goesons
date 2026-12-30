#!/data/data/com.termux/files/usr/bin/bash
# Neovim with C/C++ (clangd) and Java (jdtls). Run inside the project folder.
set -euo pipefail
[ -f settings.gradle ] || { echo "Run me inside the project folder"; exit 1; }

MISSING=()
for p in neovim clang openjdk-21 python wget; do
  dpkg -s "$p" 2>/dev/null | grep -q '^Status: install ok installed' || MISSING+=("$p")
done
if [ ${#MISSING[@]} -gt 0 ]; then pkg update -y; pkg install -y "${MISSING[@]}"; fi

JDTLS=$HOME/jdtls
if [ ! -x "$JDTLS/bin/jdtls" ]; then
  mkdir -p "$JDTLS"
  wget -O "$JDTLS.tar.gz" https://download.eclipse.org/jdtls/snapshots/jdt-language-server-latest.tar.gz
  tar -xzf "$JDTLS.tar.gz" -C "$JDTLS"
  rm "$JDTLS.tar.gz"
fi

# Header paths for clangd (reuses what build-termux.sh downloaded)
GA=$HOME/buildtools/games-activity-3.0.5/prefab/modules/game-activity/include
[ -d "$GA" ] || echo "Note: $GA is missing, so run build-termux.sh once for GameActivity headers"
printf '%s\n' -xc++ -std=c++20 "-I$GA" -idirafter "$HOME/buildtools/khronos" > compile_flags.txt

CFG=$HOME/.config/nvim
mkdir -p "$CFG"
if [ -f "$CFG/init.lua" ]; then cp "$CFG/init.lua" "$CFG/init.lua.bak.$(date +%s)"; fi
cat > "$CFG/init.lua" <<'LUA'
vim.o.number = true
vim.o.expandtab = true
vim.o.shiftwidth = 4
vim.o.tabstop = 4
vim.o.completeopt = 'menu,menuone,noinsert'

local home, prefix = vim.env.HOME, vim.env.PREFIX

vim.lsp.config('clangd', {
  cmd = { 'clangd' },
  filetypes = { 'c', 'cpp' },
  root_markers = { 'compile_flags.txt', '.git' },
})

vim.lsp.config('jdtls', {
  cmd = { home .. '/jdtls/bin/jdtls', '-data', home .. '/.cache/jdtls-workspace' },
  cmd_env = { JAVA_HOME = prefix .. '/lib/jvm/java-21-openjdk' },
  filetypes = { 'java' },
  root_markers = { 'settings.gradle', '.git' },
  settings = { java = {
    import = { gradle = { enabled = false } },
    project = {
      sourcePaths = { 'app/src/main/java' },
      referencedLibraries = {
        home .. '/android-sdk/platforms/android-34/android.jar',
        home .. '/buildtools/games-activity-3.0.5/classes.jar',
      },
    },
  } },
})

vim.lsp.enable({ 'clangd', 'jdtls' })

-- completion popup from the language servers
vim.api.nvim_create_autocmd('LspAttach', {
  callback = function(ev)
    vim.lsp.completion.enable(true, ev.data.client_id, ev.buf, { autotrigger = true })
  end,
})

-- snippets: type the name, press Ctrl-j, then Tab to jump between fields
local snippets = {
  cpp = {
    logi = '__android_log_print(ANDROID_LOG_INFO, "MyGame", "${1:message}");',
    loge = '__android_log_print(ANDROID_LOG_ERROR, "MyGame", "${1:message}");',
    ['for'] = 'for (int ${1:i} = 0; $1 < ${2:n}; ++$1) {\n\t$0\n}',
    class = 'class ${1:Name} {\npublic:\n\t$0\nprivate:\n};',
    uniform = 'glGetUniformLocation(program_, "${1:uName}")',
  },
  java = {
    log = 'android.util.Log.d("MyGame", "${1:message}");',
    ['for'] = 'for (int ${1:i} = 0; $1 < ${2:n}; $1++) {\n\t$0\n}',
    method = 'private void ${1:name}() {\n\t$0\n}',
  },
}

vim.keymap.set('i', '<C-j>', function()
  local row, col = unpack(vim.api.nvim_win_get_cursor(0))
  local word = vim.api.nvim_get_current_line():sub(1, col):match('[%w_]+$')
  local body = word and (snippets[vim.bo.filetype] or {})[word]
  if not body then return end
  vim.api.nvim_buf_set_text(0, row - 1, col - #word, row - 1, col, {})
  vim.snippet.expand(body)
end)
LUA
echo "Done. Try: nvim app/src/main/cpp/main.cpp"
