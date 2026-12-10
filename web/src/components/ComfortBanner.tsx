import { TriangleAlert } from 'lucide-react'
import { COMFORT } from '../lib/climate'
import type { Reading } from '../types'

export function ComfortBanner({ latest }: { latest: Reading }) {
  return (
    <div role="status" className="flex items-start gap-3 rounded-[10px] bg-warn-bg px-4 py-3.5 text-sm text-warn">
      <TriangleAlert size={18} className="mt-0.5 shrink-0" aria-hidden />
      <p>
        Conditions are outside the comfort range ({latest.temp.toFixed(1)}°C, {latest.rh}% humidity). The
        configured range is {COMFORT.tempMin}-{COMFORT.tempMax}°C and {COMFORT.rhMin}-{COMFORT.rhMax}% humidity.
      </p>
    </div>
  )
}
