import { useConfigStore } from '../store/config'

export function useFoodManager() {
    const config = useConfigStore()
    const tileCount = () => Math.floor(config.canvasWidth / config.gridSize)

    const generateFood = (foods, players) => {
        if (foods.length >= config.maxFoods) return

        let pos
        const occupied = new Set()
        players.forEach(p => {
            p.snake.forEach(seg => occupied.add(`${seg.x},${seg.y}`))
        })
        foods.forEach(f => occupied.add(`${f.x},${f.y}`))

        let attempts = 0
        do {
            pos = {
                x: Math.floor(Math.random() * tileCount()),
                y: Math.floor(Math.random() * tileCount()),
            }
            attempts++
            // 避免极端情况下陷入死循环
            if (attempts > 100) return
        } while (occupied.has(`${pos.x},${pos.y}`))

        foods.push(pos)
    }

    return { generateFood }
}
