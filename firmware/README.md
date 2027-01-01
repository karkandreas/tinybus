# Firmware

| | File | For whom |
|---|---|---|
| **Tested** | [`tinybus.ota.bin`](tinybus.ota.bin), version 1.6.2 | Fits most people. New functions come when they have run for a while on my own buses. |
| **Beta** | in `beta/`, when there is one | Everything new first. It usually works fine, but something may fail now and then. Now: [version 1.6.3-beta.11](beta/tinybus-1.6.3-beta.11.ota.bin). |
| **Older** | [`older/`](older) | If you need to go back to a certain version. |
| **New board** | [`tinybus.factory.bin`](tinybus.factory.bin), version 1.6.2 | The first installation over USB. Not for updates. |

The same files fit TinyBus and TinyChampions. What is in each version: [version history](../CHANGELOG.md).

## Update the bus

**From version 1.5.0:** open the settings page and **Update**. Choose **Tested** or **Beta** and press the button. Or let the bus do it, with **Update by itself**:

- The bus looks for a new version once a day, and installs it at a quiet moment. Never during a match or a timer.
- It is on when you set up a new bus. On a bus that you update from an earlier version, it is off until you turn it on.
- Your settings are kept. If the new version doesn't start, or can't get on your wifi, the bus is made to go back to the old one by itself. I haven't had a bad version to try that on yet.
- With **Tested**, a bus that has a beta keeps it until a newer tested version is out.

**From 1.4.0 or older**, once. After that the bus can do it by itself:

1. [Download the file](https://github.com/karkandreas/tinybus/raw/main/firmware/tinybus.ota.bin), on your phone or computer.
2. Open the settings page of your bus and go to **Wifi and updates**.
3. Choose the file and install it. The bus restarts by itself after about half a minute. Don't unplug it while it is installing.
4. Open the settings page again, tick **Update by itself** under **Update**, and press Save.

Your wifi, stops, teams and other settings are kept. While you run a beta, the settings page says so at the top, with the version number.

## Is it safe?

The buses get their files only from this project, over an encrypted connection, and check that the file arrived whole. Only the owner of the project can change what is here. Others can copy the project, but a copy never reaches buses made from this one. If you build your own version from a copy, those buses look in your copy instead.

The bus reports nothing about you. GitHub counts how many times a file under [Releases](https://github.com/karkandreas/tinybus/releases) is downloaded, and that number is all I see: not who, and not where.

**Tell me how it goes**, also when it works. **Report a problem** on the settings page fills in the version for you, or [write here](https://github.com/karkandreas/tinybus/issues). Say what you did and what happened. A photo of the screen helps. Don't include your football-data.org key or your wifi password.

## Go back

Open **Update**, choose the version you want and press the button. An even older one is in [`older/`](older): download it, and install it from a file at the bottom of **Update**. Wifi, stops and teams are kept. Settings that only the newer version knows, such as news sources, are left out by the older one. Version 1.4.0 has room for five teams and calendars. To be safe, save your settings with **Backup** first.

If the bus no longer opens its settings page, install the tested version over USB with [the web installer](https://karkandreas.github.io/tinybus/install.html). You then have to set it up again.
