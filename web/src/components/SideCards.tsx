import type { LatestSensorData } from '../types'
import { Card } from './Card'

const labelClass = 'text-[13px] text-muted'

export function ComfortCard({ percent }: { percent: number }) {
  return (
    <Card>
      <p className={labelClass}>Comfortable readings, last 24 hours</p>
      <p className="mt-2 text-3xl font-bold">{percent}%</p>
      <div
        className="mt-3 h-2 rounded-full bg-page"
        role="progressbar"
        aria-valuenow={percent}
        aria-valuemin={0}
        aria-valuemax={100}
        aria-label="Comfortable readings"
      >
        <div className="h-full rounded-full bg-accent" style={{ width: `${percent}%` }} />
      </div>
    </Card>
  )
}

export function InsightCard({ text }: { text: string }) {
  return (
    <Card>
      <p className={labelClass}>Temperature insight</p>
      <p className="mt-3 text-sm leading-relaxed">{text}</p>
    </Card>
  )
}

function sensorStatus(status?: string): string {
  if (status === 'OK') return 'OK'
  if (status === 'ERROR') return 'Error'
  return 'No reading'
}

export function DeviceCard({ latest, lastUpdated }: { latest: LatestSensorData | null; lastUpdated: string }) {
  const rows = [
    { label: 'Controller', value: 'ESP32' },
    { label: 'DHT22', value: sensorStatus(latest?.DHT22?.Status) },
    { label: 'DS18B20', value: sensorStatus(latest?.DS18B20?.Status) },
    { label: 'DS18B20 temperature', value: typeof latest?.DS18B20?.Temperature === 'number' ? `${latest.DS18B20.Temperature.toFixed(1)}°C` : '—' },
    { label: 'Upload interval', value: '15 minutes' },
    { label: 'Last update', value: lastUpdated },
  ]

  return (
    <Card>
      <p className={labelClass}>Device status</p>
      <dl className="mt-3 divide-y divide-line text-sm">
        {rows.map((row) => (
          <div key={row.label} className="flex justify-between gap-3 py-2.5">
            <dt className="text-muted">{row.label}</dt>
            <dd className={`text-right font-semibold ${row.value === 'Error' ? 'text-bad' : ''}`}>{row.value}</dd>
          </div>
        ))}
      </dl>
    </Card>
  )
}
