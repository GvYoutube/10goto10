#!/bin/sh
set -eu
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ask_yes_no() {
    while :; do
        printf '%s' "$1"
        IFS= read -r answer || return 1
        case "$answer" in
            [yY]) return 0 ;;
            [nN]) return 1 ;;
            *) printf 'Please answer y or n.\n' ;;
        esac
    done
}
printf '\033[32mWelcome to 10goto10!\033[0m\n'
compiled=no
# TODO: fix this to where it detects if 10goto10_emu exists as a compiled exec
if ask_yes_no 'Would you like to compile the emulator first? This is required if you want to use the emulator to start or run a BASIC program. [y/n] '; then
    make -C "$script_dir" 10goto10
    compiled=yes
fi
printf '\033[37mWould you like to (S)tart BASIC mode, or would you like to (R)un a file? [s/r?] \033[0m'
IFS= read -r choice || exit 0
case "$choice" in
    [sS]) mode=s ;;
    [rR]) mode=r ;;
    *) printf 'Please enter S or R.\n' >&2; exit 1 ;;
esac
if [ "$compiled" = no ]; then
    if ! ask_yes_no 'The emulator needs to be compiled. Compile it now? [y/n] '; then
        exit 0
    fi
    make -C "$script_dir" 10goto10
fi
exec "$script_dir/10goto10_emu" "$mode"

