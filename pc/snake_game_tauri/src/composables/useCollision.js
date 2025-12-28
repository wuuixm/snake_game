import { useConfigStore } from '../store/config'

export function useCollision() {
    const config = useConfigStore()
    const tileCount = () => Math.floor(config.canvasWidth / config.gridSize)

    const applyCollisions = (players, newHeads) => {
        // 越界 + 自撞
        newHeads.forEach((head, idx) => {
            const player = players[idx]
            if (!player || !player.alive || !head) return
            if (head.x < 0 || head.x >= tileCount() || head.y < 0 || head.y >= tileCount()) {
                player.alive = false
                return
            }
            if (player.snake.some(seg => seg.x === head.x && seg.y === head.y)) {
                player.alive = false
            }
        })

        // 互撞（撞别人身体）
        newHeads.forEach((head, idx) => {
            const player = players[idx]
            if (!player || !player.alive || !head) return
            players.forEach((other, jdx) => {
                if (idx === jdx || !other.alive) return
                if (other.snake.some(seg => seg.x === head.x && seg.y === head.y)) {
                    player.alive = false
                }
            })
        })

        // 头对头碰撞（同坐标的头都出局）
        const headMap = new Map()
        newHeads.forEach((head, idx) => {
            const player = players[idx]
            if (!player || !player.alive || !head) return
            const key = `${head.x},${head.y}`
            const arr = headMap.get(key) || []
            arr.push(idx)
            headMap.set(key, arr)
        })
        headMap.forEach((arr) => {
            if (arr.length > 1) {
                arr.forEach(i => { if (players[i]) players[i].alive = false })
            }
        })
    }

    return { applyCollisions }
}
