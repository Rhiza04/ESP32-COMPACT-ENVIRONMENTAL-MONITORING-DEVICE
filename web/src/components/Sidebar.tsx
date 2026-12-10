import { Menu } from 'lucide-react'
import type { Page } from '../types'
import { NAV } from './nav'

interface Props {
  page: Page
  onNavigate: (page: Page) => void
  collapsed: boolean
  onToggle: () => void
}

export function Sidebar({ page, onNavigate, collapsed, onToggle }: Props) {
  return (
    <aside
      className={`hidden shrink-0 flex-col border-r border-line bg-white transition-[width] duration-200 md:flex ${collapsed ? 'w-[72px]' : 'w-60'
        }`}
    >
      <div className={`flex h-[88px] items-start pt-6 ${collapsed ? 'justify-center' : 'justify-between pl-6 pr-4'}`}>
        {!collapsed && <span className="text-xl font-bold leading-9">RaIoT</span>}
        <button
          type="button"
          onClick={onToggle}
          aria-label={collapsed ? 'Expand sidebar' : 'Collapse sidebar'}
          aria-expanded={!collapsed}
          className="grid size-9 place-items-center rounded-lg border border-line bg-page text-muted hover:text-ink focus-visible:outline-2 focus-visible:outline-accent"
        >
          <Menu size={18} />
        </button>
      </div>

      <nav className={`flex flex-col gap-2 ${collapsed ? 'px-3' : 'px-4'}`} aria-label="Main">
        {NAV.map(({ id, label, Icon }) => {
          const active = id === page
          return (
            <button
              key={id}
              type="button"
              title={collapsed ? label : undefined}
              aria-current={active ? 'page' : undefined}
              onClick={() => onNavigate(id)}
              className={`flex h-11 items-center gap-4 rounded-lg text-[15px] focus-visible:outline-2 focus-visible:outline-accent ${collapsed ? 'justify-center' : 'px-4'
                } ${active ? 'bg-accent-soft font-semibold text-accent' : 'text-muted hover:bg-page'}`}
            >
              <Icon size={20} aria-hidden />
              {collapsed ? <span className="sr-only">{label}</span> : label}
            </button>
          )
        })}
      </nav>
    </aside>
  )
}
