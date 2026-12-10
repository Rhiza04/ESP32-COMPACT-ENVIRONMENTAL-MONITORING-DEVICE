import { useState } from 'react'
import { BottomNav } from './components/BottomNav'
import { NAV } from './components/nav'
import { Sidebar } from './components/Sidebar'
import { useNow } from './hooks/useNow'
import { useSensorData } from './useSensorData'
import { formatRelative } from './lib/format'
import { Analysis } from './pages/Analysis'
import { History } from './pages/History'
import { Home } from './pages/Home'
import { Settings } from './pages/Settings'
import type { Page } from './types'
import { firebaseConfigured } from './firebase'

export default function App() {
  const [page, setPage] = useState<Page>('home')
  const [collapsed, setCollapsed] = useState(false)
  const { latest, readings, loading, error } = useSensorData()
  const now = useNow()
  const lastUpdated = latest?.TimestampUnixMs ? formatRelative(latest.TimestampUnixMs, now) : 'No data'

  return (
    <div className="flex min-h-dvh">
      <Sidebar page={page} onNavigate={setPage} collapsed={collapsed} onToggle={() => setCollapsed((value) => !value)} />
      <main className="min-w-0 flex-1 overflow-y-auto pb-20 md:pb-0">
        <div className="mx-auto max-w-[1200px] p-4 md:p-8">
          {!firebaseConfigured && (
            <div className="mb-6 rounded-xl border border-warn bg-warn-bg p-4 text-sm text-warn">
              <strong>Firebase setup required.</strong> Copy <code>.env.example</code> to <code>.env.local</code>,
              fill in your Firebase web app configuration, then restart the dev server.
            </div>
          )}
          {error && (
            <div role="alert" className="mb-6 rounded-xl border border-bad bg-bad-bg p-4 text-sm text-bad">
              <strong>Firebase data error:</strong> {error}
            </div>
          )}

          {page === 'home' && <Home readings={readings} latest={latest} now={now} loading={loading} />}
          {page === 'history' && <History readings={readings} />}
          {page === 'analysis' && <Analysis readings={readings} />}
          {page === 'settings' && (
            <Settings latest={latest} lastUpdated={lastUpdated} firebaseConfigured={firebaseConfigured} />
          )}
          {page !== 'home' && (
            <p className="sr-only" aria-live="polite">
              {NAV.find((item) => item.id === page)?.label} page
            </p>
          )}
        </div>
      </main>
      <BottomNav page={page} onNavigate={setPage} />
    </div>
  )
}
