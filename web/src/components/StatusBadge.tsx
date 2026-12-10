export function StatusBadge({ online }: { online: boolean }) {
  return (
    <span
      role="status"
      className={`rounded-full px-4 py-1.5 text-[13px] font-semibold ${
        online ? 'bg-ok-bg text-ok' : 'bg-bad-bg text-bad'
      }`}
    >
      <span aria-hidden className="mr-2 inline-block size-2 rounded-full bg-current" />
      {online ? 'System active' : 'System offline'}
    </span>
  )
}
