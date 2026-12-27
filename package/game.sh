TITLE="GTA III" DISC_ID=SLUS_200.62 DISC_MB=900 DISC_LAST=data
NEEDS=(data/gta3.dat models/gta3.img)
disc_make() { ./ps2import "$1" "$2" gamefiles && echo "made from the PlayStation 2's disc" > "$2/additions.txt"; }
prepare() {
	[ "$(head -c 9 game/additions.txt 2> /dev/null)" = "made from" ] || add_files || return 1
	[ -f game/re3.ini ] && grep -q '^FrameLimiter=' game/re3.ini || cat re3.ini.default >> game/re3.ini # settings: the menu changes them
}
play() { (cd game && RW_VK_CACHE_DIR=$GAMEDIR/cache exec ../re3); }
