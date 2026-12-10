import { ChartCard } from '../components/ChartCard'
import { ComfortBanner } from '../components/ComfortBanner'
import { MetricCard } from '../components/MetricCard'
import { ComfortCard, DeviceCard, InsightCard } from '../components/SideCards'
import { StatusBadge } from '../components/StatusBadge'
import { condensationRisk, dewPoint, heatIndex, humidityLabel, isComfortable } from '../lib/climate'
import { formatRelative } from '../lib/format'
import { comfortPercent, insightText } from '../lib/insights'
import type { LatestSensorData, Reading } from '../types'

const MINUTE = 60 * 1000
const ACTIVE_WINDOW = 20 * MINUTE

interface Props {
  readings: Reading[]
  latest: LatestSensorData | null
  now: number
  loading: boolean
}

function isOnline(latest: LatestSensorData | null, now: number): boolean {
  const timestamp = latest?.TimestampUnixMs
  return typeof timestamp === 'number' && timestamp <= now && now - timestamp <= ACTIVE_WINDOW
}

function tempDelta(readings: Reading[], latest: Reading): string {
  const target = latest.ts - 60 * MINUTE
  const past = readings.find((reading) => reading.ts <= target)
  if (!past) return 'Not enough history yet'
  const delta = latest.temp - past.temp
  return `${delta >= 0 ? '+' : ''}${delta.toFixed(1)}° vs 1 hour ago`
}

export function Home({ readings, latest, now, loading }: Props) {
  const latestReading = readings[readings.length - 1]
  const lastUpdated = latest?.TimestampUnixMs ? formatRelative(latest.TimestampUnixMs, now) : 'No data'
  const humidity = latestReading?.rh
  const temperature = latestReading?.temp

  return (
    <div className="space-y-6">
      <header className="flex items-start justify-between gap-4">
        <div>
          <p className="text-[13px] font-semibold uppercase tracking-wide text-accent">ESP32 Environmental Monitor</p>
          <h1 className="mt-1 text-[28px] font-bold leading-tight">Main Dashboard</h1>
          <p className="mt-1 text-[13px] text-muted">
            {latest?.TimestampUnixMs ? `Last updated ${lastUpdated}` : 'Waiting for sensor data'}
          </p>
        </div>
        <StatusBadge online={isOnline(latest, now)} />
      </header>

      {loading && <p role="status" className="text-sm text-muted">Connecting to sensor database…</p>}
      {!loading && !latest && (
        <p role="status" className="rounded-xl border border-line bg-white p-5 text-sm text-muted">
          No sensor data has been uploaded yet. Check that the ESP32 is online and Firebase is configured.
        </p>
      )}

      <div className="grid grid-cols-2 gap-4 lg:grid-cols-4 lg:gap-6">
        <MetricCard
          label="Temperature"
          value={typeof temperature === 'number' ? `${temperature.toFixed(1)}°C` : '—'}
          sub={latestReading ? tempDelta(readings, latestReading) : 'Waiting for valid DHT22 data'}
        />
        <MetricCard
          label="Humidity"
          value={typeof humidity === 'number' ? `${humidity}%` : '—'}
          sub={typeof humidity === 'number' ? humidityLabel(humidity) : 'Waiting for valid DHT22 data'}
        />
        <MetricCard
          label="Feels like"
          value={latestReading ? `${heatIndex(latestReading.temp, latestReading.rh).toFixed(1)}°C` : '—'}
          sub="Heat index estimate"
        />
        <MetricCard
          label="Dew point"
          value={latestReading ? `${dewPoint(latestReading.temp, latestReading.rh).toFixed(1)}°C` : '—'}
          sub={latestReading ? condensationRisk(latestReading.rh) : 'Waiting for valid DHT22 data'}
        />
      </div>

      {latestReading && !isComfortable(latestReading) && <ComfortBanner latest={latestReading} />}

      <div className="grid gap-6 lg:grid-cols-12">
        <ChartCard
          className="lg:col-span-8 lg:min-h-[412px]"
          title="Temperature, last 24 hours"
          data={readings}
          dataKey="temp"
          unit="°"
          withRanges
        />
        <div className="flex flex-col gap-6 lg:col-span-4">
          <ComfortCard percent={comfortPercent(readings)} />
          <InsightCard text={insightText(readings)} />
        </div>
        <ChartCard
          className="lg:col-span-8 lg:min-h-[224px]"
          title="Humidity, last 24 hours"
          data={readings}
          dataKey="rh"
          unit="%"
          withRanges
        />
        <div className="lg:col-span-4">
          <DeviceCard latest={latest} lastUpdated={lastUpdated} />
        </div>
      </div>
    </div>
  )
}
