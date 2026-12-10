import { Card } from '../components/Card'
import { DeviceCard } from '../components/SideCards'
import type { LatestSensorData } from '../types'

export function Settings({
  latest,
  lastUpdated,
  firebaseConfigured,
}: {
  latest: LatestSensorData | null
  lastUpdated: string
  firebaseConfigured: boolean
}) {
  return (
    <div className="space-y-6">
      <header>
        <h1 className="text-[28px] font-bold leading-tight">Device settings</h1>
        <p className="mt-1 text-[13px] text-muted">Connection and hardware information for this monitor.</p>
      </header>
      <div className="grid gap-6 lg:grid-cols-2">
        <DeviceCard latest={latest} lastUpdated={lastUpdated} />
        <Card>
          <h2 className="font-bold">Database connection</h2>
          <p className="mt-3 text-sm">
            Firebase Realtime Database: <strong>{firebaseConfigured ? 'Configured' : 'Not configured'}</strong>
          </p>
          <p className="mt-2 text-sm text-muted">
            Set the VITE_FIREBASE_* values in <code>.env.local</code>. The web app listens to the latest sensor values
            and the seven most recent days of history.
          </p>
          <p className="mt-3 text-sm text-muted">
            The system is shown as active when a database update has arrived within the last 20 minutes.
          </p>
        </Card>
      </div>
    </div>
  )
}
