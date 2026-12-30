# Firmware

| | File | For whom |
|---|---|---|
| **Tested** | [`tinybus.ota.bin`](tinybus.ota.bin), version 1.4.0 | Everybody. Choose this one if you are not sure. |
| **Beta** | [`beta/tinybus-1.5.0-beta.2.ota.bin`](beta/tinybus-1.5.0-beta.2.ota.bin) | You who want the newest functions first, and can live with something failing. |
| **Older** | [`older/`](older) | If you need to go back to a certain version. |
| **New board** | [`tinybus.factory.bin`](tinybus.factory.bin), version 1.4.0 | The first installation over USB. Not for updates. |

The same files fit TinyBus and TinyChampions. What is in each version: [version history](../CHANGELOG.md).

## Try the beta

1. Open the file above on GitHub and choose **Download raw file**.
2. Open the settings page of your bus and go to **Wifi and updates**.
3. Choose the file and install it. The bus restarts by itself after about half a minute. Don't unplug it while it is installing.

Your wifi, stops, teams and other settings are kept. While you run a beta, the settings page says so at the top, with the version number.

**Tell me how it goes**, also when it works: [write here](https://github.com/karkandreas/tinybus/issues). Say which version you have, what you did and what happened. A photo of the screen helps. Don't include your football-data.org key or your wifi password.

## Go back

Do the same with [`tinybus.ota.bin`](tinybus.ota.bin). Wifi, stops and teams are kept. Settings that only the beta knows, such as news sources, are ignored by the older version and must be entered again if you return to the beta. Version 1.4.0 has room for five teams and calendars, so a sixth is left out. To be safe, save your settings to a file first: **Wifi and updates**, **Backup, and the same setup on several buses**.

If the bus no longer opens its settings page, install the tested version over USB with [the web installer](https://karkandreas.github.io/tinybus/install.html). You then have to set it up again.
