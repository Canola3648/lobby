# Lobby — interface specification

Reference: mockup in `mockup/` (open `Main.dc.html` in the canvas) and online at https://claude.ai/artifact/LA7Bc2t5TSjdMHYvfk3GTX. Reference resolution: 1280×720.

The interface is in English by default; Brazilian Portuguese is a translation picked from the system language (`assets/i18n/pt_BR.json`).

## Look

- Dark theme: background #2B2B2F, panels #232327 / #3A3A40, text #EDEDF0, secondary text #A5A5AD, lines #47474E.
- Accent color (selection cursor): mint green #58D8A4, adjustable.
- Selected item: 3–4 px border in the accent color. It is the main navigation cue.
- Reference font: Inter.
- Standard screen layout: header (icon + title, line below), side menu on the left + content on the right, footer with the device drawing on the left and the button hints on the right.
- Settings rows: label on the left, value in the accent color on the right, explanation in gray below.
- Choice panel: rises from the bottom over the darkened screen; current option with a circle and ✓.
- Confirmation dialog: centered card with two options side by side (e.g. Cancel / Delete).
- Administrator icon: golden ring (#F2C14E) inside the border, on every screen. Different from the accent color so it does not look "selected".

## Names (Switch → Lobby)

| Switch | Lobby |
|---|---|
| News | News |
| Nintendo eShop | Shop |
| Album | Gallery |
| Virtual game cards | Digital cartridges |
| GameShare | Shared game |
| Mii | Avatar |
| amiibo | NFC figures |
| Friend code SW-… | User ID LB-… |
| System Settings | System Settings |
| Sleep mode | Sleep mode |
| Parental controls | Parental controls |
| Nintendo Switch Online (1st shortcut) | Browser (QtWebEngine) |

## Screen flow

### First boot (only the first time)
1. Welcome: "Hi, <nickname>." and what was detected in the system (language, time zone, network, user).
2. Administrator: if the user is not in the sudo group, offers "Make <nickname> an administrator?" asking for the root password once (Not now / Make administrator). The step disappears if they already are an admin.
3. Your profile: choose an icon; nickname already filled with the Linux one; password with an optional "Change password" (current password, new, confirm).
4. "All set, <nickname>!" → Start goes straight to Home (without going through the lock screen).

### Lock screen
- "Featured" column on the left (3 cards with an indicator), Home button in the center, "A Continue" at the bottom, time/Wi-Fi/battery at the top right, "Y Featured" at the bottom left.
- On continue: "Press the same button three times." with 3 dots; B goes back.

### Home
- Top: user icon (opens the User page); time, Wi-Fi, battery.
- Name of the selected game above the row.
- Fixed row of 12 tiles (with a game or empty), 4 whole ones visible + ~30% of the 5th, Netflix-style scrolling; the last position stops with a 60 px margin. No arrows in the final system: controller/keyboard scroll through the selection; the mouse scrolls with the wheel or by clicking the cut-off tile.
- 9 round shortcuts: Browser, News, Shop, Gallery, Digital cartridges, Controllers, Shared game, System Settings, Power. The name of the selected shortcut shows below.
- Footer: + Options, A Start.

### News
- Header with a "New" badge (channel with news) and a "Find channels" button.
- "Featured" and "Most recent": cards with an image, an "Available now" strip for releases, the channel icon and a title of up to 3 lines.
- Find channels: list with icon, name, "New" label, publisher and "Following"; on the right, keyword search and the All channels / Followed channels filter.
- News screen: image, title, date, text.
- Footer: Y Channel list, X Favorites list, B Back, A OK.

### Gallery
- Reads Pictures and Videos (XDG). Grid of 4 per row (16:9), videos with their duration.
- Full-screen viewer: game name and date at the top, previous/next, position (3/16), A Edit and post, Y Details, B Back.
- Footer: Y Filter, X Multiple selection, B Back, A Open.

### User page
- Menu: Profile | Friend list, Popular, Online play invitations, Friend suggestions, Add friend | User settings (dividers after Profile and before User settings).
- Profile: big icon with a pencil (opens Edit icon); nickname with a pencil (opens the keyboard); "Offline" with "?"; user ID; Play history (with "?").
- User settings: Profile settings (Nickname → keyboard; Edit icon → editor; Play history settings), Friend settings, Manage blocked users list, Gallery (Social media posts), User help. **No Account, Online service or Shop.**
- Edit icon: Character (initial, shield, star, bolt, heart, controller) and Background (8 colors), big preview, OK / B Cancel.
- Play history: "Who can see your play history?" (All users, Friends, Best friends, Nobody) and "Delete play history" with confirmation.
- Friend settings: "Your user ID" at the top; Who can see if you are online? (All friends, Best friends, Nobody); Receive friend requests (Yes/No); Friend notification settings; Issue new user ID (dialog: "you will not be able to get another ID for 30 days").
- Friend notifications: Friend requests, Online users, Notify when friends come online, Invitation notifications, Voice chat notifications.

### System Settings
16 sections with dividers: Support and safety | Airplane mode, Screen brightness, Bluetooth audio, Screen lock | Parental controls, Internet, Data management, Users, Avatar, NFC figures | Themes, Notifications, Sleep mode | Controllers and sensors, System. Data management shows two bars at the top (system disk and card/external disk) with the free space.

### Virtual keyboard
- Opens only when the last device is a controller and no physical keyboard is in use.
- Translucent (blurred) top part over the screen that opened it: prompt ("Enter a nickname."), big text over an underline, counter (e.g. 4/10).
- Rows: `1–0 =`, `q–p °`, `a–l ç ª`, `z–m , . - +`; below: language, Shift, tabs ABC / #+= / ÀÁÂ / ÑŃŅ, Space (Y). Right column: Delete (B), Enter (disabled in a one-line field), OK (+).
- Footer: L ←, R →, stick = Uppercase, X Cancel, A Select.

### Others
- Digital cartridges, Controllers and Power/Sleep mode follow the Switch screenshots.
- iOS-style password card for polkit requests (not drawn in the mockup yet).

## Footer: glyphs by position

| Role (Switch name) | Handheld / Xbox | PlayStation | Nintendo | Keyboard and mouse |
|---|---|---|---|---|
| Confirm (A) | A | ✕ | A | Enter |
| Back (B) | B | ○ | B | Esc |
| Top button (X) | Y | △ | X | F1 |
| Left button (Y) | X | □ | Y | F2 |
| + | ≡ | OPT | + | F3 |

## Reusable components
- User icon (size, background, drawing, round/square, admin ring).
- Generic settings row: yes/no, choice (panel), link to another screen, confirmation (dialog).
- Footer with hints and the device drawing.
- Virtual keyboard.
