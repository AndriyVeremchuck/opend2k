#!/usr/bin/env bash
# Dusha fork OpenD2K: одна команда, щоб грати.
#   git clone https://github.com/AndriyVeremchuck/opend2k && cd opend2k && ./play.sh
# Завантажує готову гру, графіку, ролик і музику в теку game/ і запускає її.
# Нічого не ставить у систему. Повторний запуск бере вже завантажене.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"
source ./play.conf                       # TAG, PACK_URL, PACK_SHA256
REPO=https://github.com/AndriyVeremchuck/opend2k
ROOT=$PWD; GAME=$ROOT/game; CACHE=$GAME/.download
say()  { printf '\n\033[1;33m%s\033[0m\n' "$*"; }
die()  { printf '\n\033[1;31m%s\033[0m\n' "$*" >&2; exit 1; }
need() { command -v "$1" >/dev/null 2>&1 || die "Бракує програми «$1». Встановіть її і запустіть ./play.sh знову."; }

get() { # адреса, файл, sha256
  local out=$CACHE/$2
  if [[ -f $out ]] && echo "$3  $out" | sha256sum -c --status; then return; fi
  say "Завантажую $2"
  curl -fL --retry 5 --retry-delay 3 -C - --progress-bar -o "$out.part" "$1" ||
    { rm -f "$out.part"; curl -fL --retry 5 --progress-bar -o "$out.part" "$1"; } || die "Не вдалося завантажити $1"
  echo "$3  $out.part" | sha256sum -c --status || { mv -f "$out.part" "$out.bad"; die "Файл $2 пошкоджений. Запустіть ./play.sh ще раз."; }
  mv -f "$out.part" "$out"
}
sum() { awk -v f="$1" '$2==f || $2=="*"f {print $1}' "$CACHE/SHA256SUMS"; }
fork() { # файл із випуску форка
  local s; s=$(sum "$1"); [[ -n $s ]] || die "У випуску $TAG немає файлу $1"
  get "$REPO/releases/download/$TAG/$1" "$1" "$s"
}
unpack() { # файл, куди; лише раз для кожного вмісту
  local mark; mark=$CACHE/$1.$(sha256sum "$CACHE/$1" | cut -c1-16).ok
  [[ -f $mark ]] && return
  say "Розпаковую $1"; mkdir -p "$2"
  case $1 in *.zip) unzip -qo "$CACHE/$1" -d "$2";; *.tar.gz) tar -xzf "$CACHE/$1" -C "$2";; esac
  touch "$mark"
}

[[ $(uname -s) == Linux ]] || die "play.sh працює на Linux. Для Windows і macOS збирайте з коду: docs/building.md"
for p in curl sha256sum tar unzip; do need $p; done
mkdir -p "$CACHE" "$GAME/UserData/artpacks" "$GAME/UserData/soundtracks"
[[ -e $GAME/portable.txt ]] || : > "$GAME/portable.txt"      # усе своє гра тримає в game/UserData

curl -fsSL --retry 3 -o "$CACHE/SHA256SUMS" "$REPO/releases/download/$TAG/SHA256SUMS" ||
  [[ -f $CACHE/SHA256SUMS ]] || die "Не бачу випуску $TAG. Перевірте інтернет."

if [[ $(uname -m) == x86_64 && ${1:-} != --build ]]; then
  fork dusha-linux-x86_64.tar.gz; unpack dusha-linux-x86_64.tar.gz "$GAME"
else
  for p in cmake ninja c++; do need $p; done
  say "Збираю гру з коду"; cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && ninja -C build
  cp -f build/d2k "$GAME/"; cp -rfT assets "$GAME/assets"
fi
get "$PACK_URL" redesign-pack.zip "$PACK_SHA256";  unpack redesign-pack.zip "$GAME/UserData/artpacks"
fork dusha-content.tar.gz;                         unpack dusha-content.tar.gz "$GAME"   # моделі форка, музика, ролик меню

if [[ -z $(find "$GAME/UserData" -maxdepth 4 -iname 'Templates.bin' -print -quit 2>/dev/null) ]]; then
  say "Останній крок, лише першого разу"
  cat <<'T'
Гра попросить файли Dune 2000: диск 1998 року, встановлену гру
або інсталятор «Dune 2000 Gruntmods Edition». Вкажіть його у вікні,
гра розпакує все сама. Ці файли належать EA, тому їх тут немає.
T
fi
say "Запускаю"
cd "$GAME"; [[ ${1:-} == --build ]] && shift; exec ./d2k "$@"
