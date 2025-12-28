import { ref, computed, watch } from 'vue'
import { DEFAULT_SPEED, MIN_SPEED, MAX_SPEED, CONTROL, PLAYER_COLORS } from '../constants/game'
import { useConfigStore } from '../store/config'
import { useRenderer } from './useRenderer'
import { useFoodManager } from './useFoodManager'
import { useCollision } from './useCollision'
import { useSnakeMover } from './useSnakeMover'

export function useGameEngine({ bluetoothStore, canvasRef, gameSpeedRef }) {
    const config = useConfigStore()
    const players = ref([])
    const foods = ref([])
    const prepareStatus = ref('waiting') // waiting, countdown, ready
    const countdown = ref(null)
    const gameStatus = ref(null) // running | over | null
    const readyCount = ref(0)
    const totalPlayers = ref(0)
    const showPostGameChoice = ref(false)
    const isRunning = ref(false)

    let gameLoop = null
    let countdownTimer = null
    let foodTimer = null

    const tileCount = () => Math.floor(config.canvasWidth / config.gridSize)
    const { render: renderFrame } = useRenderer({ canvasRef, tileCount: tileCount() })
    const drawGame = () => renderFrame(players.value, foods.value)
    const { generateFood: doGenerateFood } = useFoodManager()
    const generateFood = () => doGenerateFood(foods.value, players.value)
    const { applyCollisions } = useCollision()
    const { applyPendingDirections, buildHeads, moveAndEat } = useSnakeMover()

    const gameStatusLabel = computed(() => {
        if (prepareStatus.value === 'countdown') return '倒计时'
        if (gameStatus.value === 'over') return '已结束'
        if (isRunning.value) return '进行中'
        return '等待'
    })

    const initPlayers = () => {
        const connected = bluetoothStore.connectedDevices
        totalPlayers.value = connected.length
        readyCount.value = 0
        players.value = connected.map((dev, idx) => ({
            deviceId: dev.id,
            name: dev.name || `玩家${idx + 1}`,
            color: (config.playerColors || PLAYER_COLORS)[idx % (config.playerColors || PLAYER_COLORS).length],
            snake: [
                { x: 3 + idx * 2, y: 3 + idx * 2 },
                { x: 2 + idx * 2, y: 3 + idx * 2 },
                { x: 1 + idx * 2, y: 3 + idx * 2 },
            ],
            direction: { x: 1, y: 0 },
            pendingDir: null,
            score: 0,
            alive: true,
            ready: false,
            wantsQuit: false,
        }))
        foods.value = []
        generateFood()
        drawGame()
    }

    const handleDirection = (deviceId, dir) => {
        const player = players.value.find(p => p.deviceId === deviceId)
        if (!player || !player.alive) return
        if (dir === 'up' && player.direction.y === 0) player.pendingDir = { x: 0, y: -1 }
        if (dir === 'down' && player.direction.y === 0) player.pendingDir = { x: 0, y: 1 }
        if (dir === 'left' && player.direction.x === 0) player.pendingDir = { x: -1, y: 0 }
        if (dir === 'right' && player.direction.x === 0) player.pendingDir = { x: 1, y: 0 }
    }

    const handleControl = (deviceId, control) => {
        const player = players.value.find(p => p.deviceId === deviceId)
        if (!player) return
        if (control === CONTROL.READY) {
            if (!player.ready) {
                player.ready = true
                readyCount.value = players.value.filter(p => p.ready).length
                if (readyCount.value === players.value.length && players.value.length > 0) {
                    startCountdown()
                }
            }
        } else if (control === CONTROL.QUIT) {
            player.wantsQuit = true
            const quitCount = players.value.filter(p => p.wantsQuit).length
            if (quitCount === players.value.length) {
                showPostGameChoice.value = true
            }
        }
    }

    const updateGame = () => {
        // 一个tick：应用输入 -> 推进蛇 -> 判定 -> 绘制
        applyPendingDirections(players.value)

        const newHeads = buildHeads(players.value)
        applyCollisions(players.value, newHeads)
        moveAndEat(players.value, newHeads, foods.value)

        drawGame()

        const aliveCount = players.value.filter(p => p.alive).length
        const total = players.value.length
        if (aliveCount === 0 || (total > 1 && aliveCount <= 1)) {
            endGame()
        }
    }

    const startCountdown = () => {
        if (gameLoop || countdownTimer) return
        prepareStatus.value = 'countdown'
        countdown.value = 3
        countdownTimer = setInterval(() => {
            countdown.value -= 1
            if (countdown.value <= 0) {
                clearInterval(countdownTimer)
                countdownTimer = null
                startGame()
            }
        }, 1000)
    }

    const startGame = () => {
        if (gameLoop) return
        prepareStatus.value = null
        gameStatus.value = 'running'
        countdown.value = null
        initPlayers()
        // 核心循环 + 补食定时器
        gameLoop = setInterval(updateGame, gameSpeedRef.value || DEFAULT_SPEED)
        foodTimer = setInterval(generateFood, 2000)
        isRunning.value = true
    }

    const stopTimers = () => {
        if (gameLoop) {
            clearInterval(gameLoop)
            gameLoop = null
        }
        if (countdownTimer) {
            clearInterval(countdownTimer)
            countdownTimer = null
        }
        if (foodTimer) {
            clearInterval(foodTimer)
            foodTimer = null
        }
    }

    const endGame = () => {
        stopTimers()
        isRunning.value = false
        gameStatus.value = 'over'
        prepareStatus.value = 'waiting'
    }

    const restartGame = () => {
        showPostGameChoice.value = false
        gameStatus.value = null
        prepareStatus.value = 'waiting'
        players.value.forEach(p => {
            p.ready = false
            p.alive = true
            p.score = 0
            p.wantsQuit = false
        })
        readyCount.value = 0
        initPlayers()
        drawGame()
    }

    watch(gameSpeedRef, (newSpeed) => {
        if (!gameLoop) return
        const safeSpeed = Math.max(MIN_SPEED, Math.min(MAX_SPEED, newSpeed || DEFAULT_SPEED))
        clearInterval(gameLoop)
        gameLoop = setInterval(updateGame, safeSpeed)
    })

    return {
        players,
        foods,
        prepareStatus,
        countdown,
        gameStatus,
        readyCount,
        totalPlayers,
        showPostGameChoice,
        isRunning,
        gameStatusLabel,
        drawGame,
        generateFood,
        initPlayers,
        handleDirection,
        handleControl,
        startCountdown,
        startGame,
        endGame,
        restartGame,
        stopTimers,
    }
}
