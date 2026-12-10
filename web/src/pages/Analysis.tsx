import { ComfortCard, InsightCard } from '../components/SideCards'
import { COMFORT } from '../lib/climate'
import { comfortPercent, insightText } from '../lib/insights'
import type { Reading } from '../types'

export function Analysis({ readings }: { readings: Reading[] }) {
  return (
    <div className="space-y-6">
      <header>
        <h1 className="text-[28px] font-bold leading-tight">Analysis</h1>
        <p className="mt-1 text-[13px] text-muted">Summaries are calculated from available DHT22 history.</p>
      </header>
      <div className="grid gap-6 md:grid-cols-2">
        <ComfortCard percent={comfortPercent(readings)} />
        <InsightCard text={insightText(readings)} />
      </div>
      <div className="rounded-xl border border-line bg-white p-5">
        <h2 className="font-bold">Configured comfort range</h2>
        <p className="mt-2 text-sm text-muted">
          {COMFORT.tempMin}–{COMFORT.tempMax}°C and {COMFORT.rhMin}–{COMFORT.rhMax}% relative humidity.
        </p>
      </div>
    </div>
  )
}
