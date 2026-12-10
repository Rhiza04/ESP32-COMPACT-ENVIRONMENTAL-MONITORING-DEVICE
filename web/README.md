# ESP32 Environmental Monitor Web Dashboard

Responsive React dashboard for the ESP32 environmental monitoring device. It reads live values and historical
measurements from Firebase Realtime Database, and can be installed as a Progressive Web App.

## Run locally

From this `web` directory:

```powershell
npm install
npm run dev
```

On Windows PowerShell installations where `npm.ps1` is blocked by execution policy, use `npm.cmd`:

```powershell
npm.cmd install
npm.cmd run dev
```

## Firebase configuration

Copy `.env.example` to `.env.local` and enter the Firebase web app configuration:

```env
VITE_FIREBASE_API_KEY=
VITE_FIREBASE_AUTH_DOMAIN=
VITE_FIREBASE_DATABASE_URL=
VITE_FIREBASE_PROJECT_ID=
VITE_FIREBASE_STORAGE_BUCKET=
VITE_FIREBASE_MESSAGING_SENDER_ID=
VITE_FIREBASE_APP_ID=
```

Restart Vite after changing environment variables. Do not commit `.env.local`. Firebase browser configuration is not
a substitute for Realtime Database security rules; configure read access appropriately for your deployment.

## Data expected

The web app reads the paths written by the firmware:

- `/Sensors`: latest `TimestampUnixMs`, `TimestampReadable`, `DHT22`, and `DS18B20` values.
- `/SensorHistory/<YYYY-MM-DD_HH-MM-SS>`: historical snapshots.

DHT22 temperature and humidity are used for the room charts and comfort analysis. DS18B20 temperature is shown in
the device status panel. The system is considered active while the latest Firebase update is no more than 20 minutes
old (the device uploads every 15 minutes). Historical charts load at most 672 records, about seven days at the
current upload interval.

## Checks and production preview

```powershell
npm.cmd run lint
npm.cmd run build
npm.cmd run preview
```

The service worker is generated for production builds; use `preview` to test the installable PWA locally.
