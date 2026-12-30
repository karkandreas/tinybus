# Firmware

| | File | For whom |
|---|---|---|
| **Tested** | [`tinybus.ota.bin`](tinybus.ota.bin), version 1.4.0 | Fits most people. New functions come when they have run for a while on my own buses. |
| **Beta** | in [`beta/`](beta) | Everything new first. It usually works fine, but something may fail now and then. |
| **Older** | [`older/`](older) | If you need to go back to a certain version. |
| **New board** | [`tinybus.factory.bin`](tinybus.factory.bin), version 1.4.0 | The first installation over USB. Not for updates. |

The same files fit TinyBus and TinyChampions. What is in each version: [version history](../CHANGELOG.md).

## Update the bus

**From version 1.5.0-beta.4:** open the settings page and **Update**. Choose **Tested** or **Beta** and press the button. Or let the bus do it, with **Update by itself**:

- The bus looks for a new version once a day, and installs it at a quiet moment. Never during a match or a timer.
- It is on when you set up a new bus. On a bus that you update from an earlier version, it is off until you turn it on.
- Your settings are kept. If the new version doesn't start, or can't get on your wifi, the bus goes back to the old one by itself.
- With **Tested**, a bus that has a beta keeps it until a newer tested version is out.

**Older versions:**

1. Open the file on GitHub and choose **Download raw file**.
2. Open the settings page of your bus and go to **Wifi and updates**.
3. Choose the file and install it. The bus restarts by itself after about half a minute. Don't unplug it while it is installing.

Your wifi, stops, teams and other settings are kept. While you run a beta, the settings page says so at the top, with the version number.

## Is it safe?

The buses get their files only from this project, over an encrypted connection, and check that the file arrived whole. Only the owner of the project can change what is here. Others can copy the project, but a copy never reaches buses made from this one. If you build your own version from a copy, those buses look in your copy instead.

The bus reports nothing about you. GitHub counts how many times a file under [Releases](https://github.com/karkandreas/tinybus/releases) is downloaded, and that number is all I see: not who, and not where.

**Tell me how it goes**, also when it works. **Report a problem** on the settings page fills in the version for you, or [write here](https://github.com/karkandreas/tinybus/issues). Say what you did and what happened. A photo of the screen helps. Don't include your football-data.org key or your wifi password.

## Go back

From version 1.5.0-beta.4: open **Update**, choose **Tested** and press **Go back**. From older versions, install [`tinybus.ota.bin`](tinybus.ota.bin) in the same way as above. Wifi, stops and teams are kept. Settings that only the beta knows, such as news sources, are ignored by the older version and must be entered again if you return to the beta. Version 1.4.0 has room for five teams and calendars, so a sixth is left out. To be safe, save your settings to a file first: **Backup** (in 1.5.0-beta.2 it is under **Wifi and updates**).

If the bus no longer opens its settings page, install the tested version over USB with [the web installer](https://karkandreas.github.io/tinybus/install.html). You then have to set it up again.
