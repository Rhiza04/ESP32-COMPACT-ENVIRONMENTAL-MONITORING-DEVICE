export interface Reading {
  ts: number
  temp: number
  rh: number
}

export interface SensorReading {
  Temperature?: number
  Humidity?: number
  Status?: string
}

export interface LatestSensorData {
  TimestampUnixMs?: number
  TimestampReadable?: string
  DHT22?: SensorReading
  DS18B20?: SensorReading
}

export interface HistoryEntry extends LatestSensorData {
  key: string
}

export interface DashboardState {
  latest: LatestSensorData | null
  readings: Reading[]
  loading: boolean
  error: string | null
}

export type Page = 'home' | 'history' | 'analysis' | 'settings'
