import { useState } from 'react'
import { Area, AreaChart, CartesianGrid, ResponsiveContainer, Tooltip, XAxis, YAxis } from 'recharts'
import type { Reading } from '../types'
import { formatClock, formatDay } from '../lib/format'
import { Card } from './Card'

type Range = '1h' | '24h' | '7d'
const HOUR = 60 * 60 * 1000
const SPAN: Record<Range, number> = { '1h': HOUR, '24h': 24 * HOUR, '7d': 7 * 24 * HOUR }
const RANGES: { id: Range; label: string }[] = [
  { id: '1h', label: '1 h' },
  { id: '24h', label: '24 h' },
  { id: '7d', label: '7 d' },
]

interface Props {
  title: string
  data: Reading[]
  dataKey: 'temp' | 'rh'
  unit: string
  withRanges?: boolean
  className?: string
}

export function ChartCard({ title, data, dataKey, unit, withRanges = false, className = '' }: Props) {
  const [range, setRange] = useState<Range>('24h')
  const end = data.length ? data[data.length - 1].ts : 0
  const shown = data.filter((reading) => reading.ts >= end - SPAN[withRanges ? range : '24h'])
  const tickFormatter = (timestamp: number) => (range === '7d' && withRanges ? formatDay(timestamp) : formatClock(timestamp))
  const axis = { fontSize: 12, fill: '#6b6a65' }

  return (
    <Card className={`flex flex-col ${className}`}>
      <div className="flex items-center justify-between gap-3">
        <h2 className="text-base font-bold">{title}</h2>
        {withRanges && (
          <div role="group" aria-label="Time range" className="flex gap-2">
            {RANGES.map((item) => (
              <button
                key={item.id}
                type="button"
                aria-pressed={range === item.id}
                onClick={() => setRange(item.id)}
                className={`rounded-lg px-3 py-1.5 text-[13px] ${
                  range === item.id ? 'bg-accent-soft font-semibold text-accent' : 'bg-page text-muted'
                }`}
              >
                {item.label}
              </button>
            ))}
          </div>
        )}
      </div>

      <div className="mt-4 min-h-[200px] flex-1">
        {shown.length === 0 ? (
          <p className="pt-8 text-center text-sm text-muted">No sensor history for this time range.</p>
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <AreaChart data={shown} margin={{ top: 8, right: 8, bottom: 0, left: 0 }}>
              <CartesianGrid vertical={false} stroke="#e1e0d9" />
              <XAxis
                dataKey="ts"
                type="number"
                scale="time"
                domain={['dataMin', 'dataMax']}
                tickFormatter={tickFormatter}
                tick={axis}
                tickLine={false}
                axisLine={false}
                minTickGap={56}
              />
              <YAxis
                domain={['auto', 'auto']}
                tickFormatter={(value: number) => `${value}${unit}`}
                tick={axis}
                tickLine={false}
                axisLine={false}
                width={48}
              />
              <Tooltip
                labelFormatter={(label) =>
                  typeof label === 'number' ? `${formatDay(label)}, ${formatClock(label)}` : String(label ?? '')
                }
                formatter={(value) => [
                  `${typeof value === 'number' ? value.toFixed(1) : String(value ?? '')}${unit}`,
                  title.split(',')[0],
                ]}
              />
              <Area
                type="monotone"
                dataKey={dataKey}
                stroke="#2a78d6"
                strokeWidth={2.5}
                fill="#2a78d6"
                fillOpacity={0.1}
                dot={false}
                isAnimationActive={false}
              />
            </AreaChart>
          </ResponsiveContainer>
        )}
      </div>
    </Card>
  )
}
