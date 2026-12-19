# multiMAN stand-in

`multiman-stub.self` tests a core's return to multiMAN (patch 0020) without multiMAN. Install it as
`/dev_hdd0/game/BLES80608/USRDIR/RELOAD.SELF`, where RetroRSX looks for multiMAN.

- Every start appends its arguments to `/dev_hdd0/game/BLES80608/USRDIR/multiman-stub.log`.
- If `/dev_hdd0/game/BLES80608/USRDIR/multiman-stub-launch.txt` exists, the stub reads and deletes it, then starts the SELF on its
  first line with the other lines as arguments. multiMAN's Retro column does the same with
  `sysProcessExitSpawn2` and the ROM path as the only argument.

A test: write the launch file (a core path, then a ROM path), start `RELOAD.SELF`, quit the core with
*Quit RetroArch*, and check that the log shows a second start with no arguments.

Build it in a copy outside the repository:

```sh
cp main.c Makefile /tmp/multiman-stub/ && make -C /tmp/multiman-stub PS3DEV="$PS3DEV"
```

`scripts/ps3-test/rpcs3.sh multiman` runs this test in RPCS3.
