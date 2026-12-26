# Phone remote (experimental)

This branch adds a local touchpad and text input to ProsperoWeb v0.3.1.
It controls this browser only. No phone app or external pairing service is required.

1. In ProsperoWeb on the console, open **http://127.0.0.1:8791/pair**.
2. Enter the console's private IPv4 address and select **New QR**.
3. Scan the code with a phone on the same trusted network and open the link.
4. Keep the pairing tab open. Tap **+ Tab** on the phone to start browsing.

Use a full HTTP or HTTPS URL. Slide one finger to move, tap to click and
use two fingers to scroll. Tap an editable field with the phone pointer before
using **Insert text**. Close any console keyboard, menu or dialog first.

## Access and limitations

The HTTP server listens on IPv4 port 8791 while the browser runs. Only a
loopback page can set the pairing key. A new QR replaces the previous key.
Use **Disconnect** on the pairing page to revoke it. A key expires after
30 minutes of inactivity or when the process ends. Closing a tab does not revoke it.

Traffic is unencrypted. Use a trusted private network, keep the QR code private,
do not forward the port, and avoid passwords or other sensitive input.
The server and phone scripts have passed a Linux smoke test with simulated
input. Hardware compatibility and Safari touch behaviour still need testing.

## Credits

Built on [ProsperoWeb](https://github.com/kvaps/ProsperoWeb).
The embedded QR encoder is Kazuhiko Arase's QRCode for JavaScript (MIT),
adapted by qrcode-terminal (Apache-2.0). See the accompanying license files.
