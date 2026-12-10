import { Card } from './Card'

export function MetricCard({ label, value, sub }: { label: string; value: string; sub: string }) {
  return (
    <Card>
      <p className="text-[13px] text-muted">{label}</p>
      <p className="mt-2 text-[28px] font-bold leading-none sm:text-[34px]">{value}</p>
      <p className="mt-3 text-[13px] text-muted">{sub}</p>
    </Card>
  )
}
