import { useEffect, useState } from 'react'
import { limitToLast, onValue, orderByKey, query, ref } from '@firebase/database'
import { db, firebaseConfigured } from './firebase'
import type { DashboardState, HistoryEntry, LatestSensorData, Reading } from './types'

const HISTORY_LIMIT = 7 * 24 * 4

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === 'object' && value !== null && !Array.isArray(value)
}

function parseLatest(value: unknown): LatestSensorData | null {
  if (!isRecord(value)) return null
  return value as LatestSensorData
}

function parseHistory(value: unknown): HistoryEntry[] {
  if (!isRecord(value)) return []

  return Object.entries(value)
    .filter((entry): entry is [string, Record<string, unknown>] => isRecord(entry[1]))
    .map(([key, entry]) => ({ key, ...entry }) as HistoryEntry)
    .sort((a, b) => (a.TimestampUnixMs ?? 0) - (b.TimestampUnixMs ?? 0))
}

function toReading(entry: LatestSensorData): Reading | null {
  const timestamp = entry.TimestampUnixMs
  const dht = entry.DHT22
  if (
    typeof timestamp !== 'number' ||
    !Number.isFinite(timestamp) ||
    dht?.Status !== 'OK' ||
    typeof dht.Temperature !== 'number' ||
    !Number.isFinite(dht.Temperature) ||
    typeof dht.Humidity !== 'number' ||
    !Number.isFinite(dht.Humidity)
  ) {
    return null
  }

  return { ts: timestamp, temp: dht.Temperature, rh: dht.Humidity }
}

function toReadings(history: HistoryEntry[], latest: LatestSensorData | null): Reading[] {
  const readings = history.flatMap((entry) => {
    const reading = toReading(entry)
    return reading ? [reading] : []
  })
  const latestReading = latest ? toReading(latest) : null

  if (latestReading && !readings.some((reading) => reading.ts === latestReading.ts)) {
    readings.push(latestReading)
  }

  return readings.sort((a, b) => a.ts - b.ts)
}

export function useSensorData(): DashboardState {
  const [latest, setLatest] = useState<LatestSensorData | null>(null)
  const [history, setHistory] = useState<HistoryEntry[]>([])
  const [loading, setLoading] = useState(firebaseConfigured)
  const [error, setError] = useState<string | null>(null)

  useEffect(() => {
    if (!firebaseConfigured || !db) return

    const unsubscribeSensors = onValue(
      ref(db, 'Sensors'),
      (snapshot) => {
        setLatest(parseLatest(snapshot.val()))
        setLoading(false)
      },
      (readError) => {
        setError(readError.message)
        setLoading(false)
      },
    )
    const historyQuery = query(ref(db, 'SensorHistory'), orderByKey(), limitToLast(HISTORY_LIMIT))
    const unsubscribeHistory = onValue(
      historyQuery,
      (snapshot) => setHistory(parseHistory(snapshot.val())),
      (readError) => setError(readError.message),
    )

    return () => {
      unsubscribeSensors()
      unsubscribeHistory()
    }
  }, [])

  return { latest, readings: toReadings(history, latest), loading, error }
}
