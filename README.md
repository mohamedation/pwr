# PWR

A small APPLaunch app for **Cardputer Zero**: Restart, Shut down, or schedule a timed shutdown.

It runs the usual `systemctl reboot` / `systemctl poweroff` path (and `shutdown -h +N` for the timer), so in a sense it is just a bloated launcher wrapper — but sometimes you want that confirm-and-done feeling. Store share code: **POWR**.

<p align="center">
  <img src="./screenshot/store-home-dark.png" alt="PWR home (dark)" width="320" />
  &nbsp;
  <img src="./screenshot/store-home-light.png" alt="PWR home (light)" width="320" />
</p>
<p align="center">
  <img src="./screenshot/store-confirm-dark.png" alt="PWR confirm shutdown" width="320" />
  &nbsp;
  <img src="./screenshot/store-timer-dark.png" alt="PWR timer schedule" width="320" />
</p>

## Controls

| Key | Home | Confirm / Timer |
| --- | --- | --- |
| `Left` / `Right` (or `Z` / `C`) | Focus Restart / Shut down / Timer | Pick a delay |
| `Enter` | Open confirm (or timer delays) | Confirm / schedule |
| `0`–`9` | — | Custom minutes (timer) |
| `6` | Toggle light / dark | — |
| hold `ESC` / `4` | Exit | — |
| `ESC` | — | Cancel (also cancels a scheduled shutdown) |

Home has three actions: **Restart**, **Shut down**, and **Timer**. Timer has some predefined timers in addition to custom which accepts time in minutes.

## Install

Grab an arm64 `.deb` from [Releases](https://github.com/mohamedation/pwr/releases) or the latest CI **pwr-arm64-deb** artifact, then on the device:

```shell
sudo apt install --no-install-recommends ./PWR_0.2.0_rev1_arm64.deb
```

## Cardputer App Store

PWR is not currently listed in the official Cardputer App Store. A submission was declined because the device’s physical power switch already initiates a system shutdown ([packages#816](https://github.com/CardputerZero/packages/pull/816)). That is not a convincing reason in practice — [Discord discussion](https://discord.com/channels/968770529634955305/1575532621738549258) among Cardputer Zero users shows dissatisfaction with how the switch behaves today, and Restart or a timed power-off from APPLaunch are awkward or impossible via the switch alone. Install from [Releases](https://github.com/mohamedation/pwr/releases) instead.

## License

MIT — see [LICENSE](./LICENSE). Third-party font licenses are in `assets/fonts/LICENSE.txt`.
