import { ChartCard } from '../components/ChartCard'
import type { Reading } from '../types'

export function History({ readings }: { readings: Reading[] }) {
  return (
    <div className="space-y-6">
      <header>
        <h1 className="text-[28px] font-bold leading-tight">Sensor history</h1>
        <p className="mt-1 text-[13px] text-muted">Historical DHT22 readings saved by the ESP32.</p>
      </header>
      <ChartCard title="Temperature history" data={readings} dataKey="temp" unit="°C" withRanges className="min-h-[360px]" />
      <ChartCard title="Humidity history" data={readings} dataKey="rh" unit="%" withRanges className="min-h-[360px]" />
    </div>
  )
}
