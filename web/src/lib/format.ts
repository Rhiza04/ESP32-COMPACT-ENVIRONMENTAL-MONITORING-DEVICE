export function formatRelative(timestamp: number, now: number): string {
  const seconds = Math.max(0, Math.round((now - timestamp) / 1000))
  if (seconds < 60) return `${seconds} second${seconds === 1 ? '' : 's'} ago`
  const minutes = Math.floor(seconds / 60)
  if (minutes < 60) return `${minutes} minute${minutes === 1 ? '' : 's'} ago`
  const hours = Math.floor(minutes / 60)
  return `${hours} hour${hours === 1 ? '' : 's'} ago`
}

const timeFormatter = new Intl.DateTimeFormat('en-GB', { hour: '2-digit', minute: '2-digit' })
const dayFormatter = new Intl.DateTimeFormat('en-US', { weekday: 'short', day: 'numeric' })

export const formatClock = (timestamp: number) => timeFormatter.format(timestamp)
export const formatDay = (timestamp: number) => dayFormatter.format(timestamp)

export function formatHour12(hour: number): string {
  const normalized = ((hour % 24) + 24) % 24
  return `${normalized % 12 || 12} ${normalized < 12 ? 'AM' : 'PM'}`
}
