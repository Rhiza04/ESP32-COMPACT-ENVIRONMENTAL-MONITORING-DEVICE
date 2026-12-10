import { ChartLine, ChartScatter, House, Settings, type LucideIcon } from 'lucide-react'
import type { Page } from '../types'

export const NAV: { id: Page; label: string; Icon: LucideIcon }[] = [
  { id: 'home', label: 'Home', Icon: House },
  { id: 'history', label: 'History', Icon: ChartLine },
  { id: 'analysis', label: 'Analysis', Icon: ChartScatter },
  { id: 'settings', label: 'Settings', Icon: Settings },
]
