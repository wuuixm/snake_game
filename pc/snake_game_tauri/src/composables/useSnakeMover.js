export function useSnakeMover() {
    const applyPendingDirections = (players) => {
        players.forEach(p => {
            if (!p.alive) return
            // 只在tick边界更新朝向，避免同帧双输入导致反噬
            if (p.pendingDir) {
                p.direction = p.pendingDir
                p.pendingDir = null
            }
        })
    }

    const buildHeads = (players) => {
        return players.map(p => {
            if (!p.alive) return null
            const head = { ...p.snake[0] }
            head.x += p.direction.x
            head.y += p.direction.y
            return head
        })
    }

    const moveAndEat = (players, newHeads, foods) => {
        newHeads.forEach((head, idx) => {
            const player = players[idx]
            if (!player || !player.alive || !head) return
            player.snake.unshift(head)

            const foodIndex = foods.findIndex(f => f.x === head.x && f.y === head.y)
            if (foodIndex !== -1) {
                player.score += 10
                foods.splice(foodIndex, 1)
            } else {
                player.snake.pop()
            }
        })
    }

    return { applyPendingDirections, buildHeads, moveAndEat }
}
