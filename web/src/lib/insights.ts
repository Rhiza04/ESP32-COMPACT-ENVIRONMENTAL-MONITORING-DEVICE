import type { Reading } from '../types'
import { isComfortable } from './climate'
import { formatHour12 } from './format'

const DAY = 24 * 60 * 60 * 1000

export const last24h = (readings: Reading[]): Reading[] => {
  if (readings.length === 0) return []
  const end = readings[readings.length - 1].ts
  return readings.filter((reading) => reading.ts >= end - DAY)
}

export function comfortPercent(readings: Reading[]): number {
  const day = last24h(readings)
  if (day.length === 0) return 0
  return Math.round((day.filter(isComfortable).length / day.length) * 100)
}

export function insightText(readings: Reading[]): string {
  const day = last24h(readings)
  if (day.length === 0) return 'Not enough sensor history yet.'

  const hourly = new Map<number, { total: number; count: number }>()
  for (const reading of day) {
    const hour = new Date(reading.ts).getHours()
    const values = hourly.get(hour) ?? { total: 0, count: 0 }
    hourly.set(hour, { total: values.total + reading.temp, count: values.count + 1 })
  }

  let hottestHour = 0
  let hottestAverage = -Infinity
  for (const [hour, values] of hourly) {
    const average = values.total / values.count
    if (average > hottestAverage) {
      hottestAverage = average
      hottestHour = hour
    }
  }

  return `Warmest recorded hour is ${formatHour12(hottestHour)}-${formatHour12(hottestHour + 1)}.`
}
