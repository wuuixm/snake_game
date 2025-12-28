import { useConfigStore } from '../store/config'

export function useRenderer({ canvasRef, tileCount }) {
    const config = useConfigStore()
    const render = (players, foods) => {
        const canvasEl = canvasRef.value
        if (!canvasEl) return // canvas尚未挂载，跳过
        const ctx = canvasEl.getContext('2d')

        ctx.fillStyle = '#1a1a1a'
        ctx.fillRect(0, 0, config.canvasWidth, config.canvasHeight)

        ctx.strokeStyle = '#2a2a2a'
        ctx.lineWidth = 1
        // 网格线帮助玩家感知坐标系，避免大蛇时迷路
        for (let i = 0; i <= tileCount; i++) {
            ctx.beginPath()
            ctx.moveTo(i * config.gridSize, 0)
            ctx.lineTo(i * config.gridSize, config.canvasHeight)
            ctx.stroke()

            ctx.beginPath()
            ctx.moveTo(0, i * config.gridSize)
            ctx.lineTo(config.canvasWidth, i * config.gridSize)
            ctx.stroke()
        }

        players.forEach(player => {
            player.snake.forEach((segment, index) => {
                ctx.fillStyle = index === 0 ? player.color : `${player.color}cc`
                ctx.fillRect(
                    segment.x * config.gridSize + 1,
                    segment.y * config.gridSize + 1,
                    config.gridSize - 2,
                    config.gridSize - 2
                )
            })
        })

        ctx.fillStyle = '#ef4444'
        foods.forEach(food => {
            ctx.beginPath()
            ctx.arc(
                food.x * config.gridSize + config.gridSize / 2,
                food.y * config.gridSize + config.gridSize / 2,
                config.gridSize / 2 - 2,
                0,
                Math.PI * 2
            )
            ctx.fill()
        })

        if (players.length === 0) {
            ctx.fillStyle = 'rgba(255,255,255,0.8)'
            ctx.font = '20px sans-serif'
            ctx.fillText('未检测到玩家设备，请返回连接后再开始', 40, config.canvasHeight / 2)
        }
    }

    return { render }
}
