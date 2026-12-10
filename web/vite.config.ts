import react from '@vitejs/plugin-react'
import { defineConfig } from 'vite'
import tailwindcss from '@tailwindcss/vite'
import { VitePWA } from 'vite-plugin-pwa'

export default defineConfig({
  plugins: [
    react(),
    tailwindcss(),
    VitePWA({
      registerType: 'autoUpdate',
      includeAssets: ['pwa-192.png'],
      manifest: {
        name: 'ESP32 Environmental Monitor',
        short_name: 'ESP32 Monitor',
        description: 'ESP32 temperature and humidity monitor',
        display: 'standalone',
        start_url: '/',
        theme_color: '#2A78D6',
        background_color: '#F4F4F1',
        icons: [
          { src: '/pwa-192.png', sizes: '192x192', type: 'image/png' },
          { src: '/pwa-512.png', sizes: '512x512', type: 'image/png' },
        ],
      },
    }),
  ],
})
