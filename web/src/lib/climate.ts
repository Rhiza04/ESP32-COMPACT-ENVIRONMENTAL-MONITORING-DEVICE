import type { Reading } from '../types'

export const COMFORT = { tempMin: 24, tempMax: 28, rhMin: 40, rhMax: 70 }

export const isComfortable = (reading: Pick<Reading, 'temp' | 'rh'>) =>
  reading.temp >= COMFORT.tempMin &&
  reading.temp <= COMFORT.tempMax &&
  reading.rh >= COMFORT.rhMin &&
  reading.rh <= COMFORT.rhMax

export function dewPoint(tempC: number, humidity: number): number {
  const a = 17.62
  const b = 243.12
  const gamma = Math.log(humidity / 100) + (a * tempC) / (b + tempC)
  return (b * gamma) / (a - gamma)
}

export function heatIndex(tempC: number, humidity: number): number {
  const tempF = (tempC * 9) / 5 + 32
  const simple = 0.5 * (tempF + 61 + (tempF - 68) * 1.2 + humidity * 0.094)
  if ((simple + tempF) / 2 < 80) return ((simple - 32) * 5) / 9
  const index =
    -42.379 + 2.04901523 * tempF + 10.14333127 * humidity - 0.22475541 * tempF * humidity -
    0.00683783 * tempF * tempF - 0.05481717 * humidity * humidity +
    0.00122874 * tempF * tempF * humidity + 0.00085282 * tempF * humidity * humidity -
    0.00000199 * tempF * tempF * humidity * humidity
  return ((index - 32) * 5) / 9
}

export function humidityLabel(humidity: number): string {
  if (humidity < 40) return 'Dry'
  if (humidity <= 60) return 'Comfortable'
  if (humidity <= 70) return 'Slightly humid'
  return 'Humid'
}

export function condensationRisk(humidity: number): string {
  if (humidity >= 85) return 'High condensation risk'
  if (humidity >= 70) return 'Moderate condensation risk'
  return 'Low condensation risk'
}
