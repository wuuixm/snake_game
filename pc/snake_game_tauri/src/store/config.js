import { defineStore } from 'pinia'
import {
    DEFAULT_SPEED,
    MIN_SPEED,
    MAX_SPEED,
    CANVAS_WIDTH,
    CANVAS_HEIGHT,
    GRID_SIZE,
    MAX_FOODS,
    PLAYER_COLORS,
} from '../constants/game'

export const useConfigStore = defineStore('config', {
    state: () => ({
        gameSpeed: DEFAULT_SPEED,
        canvasWidth: CANVAS_WIDTH,
        canvasHeight: CANVAS_HEIGHT,
        gridSize: GRID_SIZE,
        maxFoods: MAX_FOODS,
        playerColors: PLAYER_COLORS,
    }),
    actions: {
        setGameSpeed(val) {
            const v = Math.max(MIN_SPEED, Math.min(MAX_SPEED, Number(val) || DEFAULT_SPEED))
            this.gameSpeed = v
        },
        setCanvasWidth(val) {
            const num = Math.max(200, Math.min(2000, Number(val) || CANVAS_WIDTH))
            // 对齐到 gridSize 的倍数，避免残余边
            this.canvasWidth = num - (num % this.gridSize)
        },
        setCanvasHeight(val) {
            const num = Math.max(200, Math.min(2000, Number(val) || CANVAS_HEIGHT))
            this.canvasHeight = num - (num % this.gridSize)
        },
        setGridSize(val) {
            const g = Math.max(8, Math.min(80, Number(val) || GRID_SIZE))
            this.gridSize = g
            // 重新对齐画布尺寸到新的网格
            this.canvasWidth = this.canvasWidth - (this.canvasWidth % g)
            this.canvasHeight = this.canvasHeight - (this.canvasHeight % g)
        },
        setMaxFoods(val) {
            const v = Math.max(1, Math.min(50, Number(val) || MAX_FOODS))
            this.maxFoods = v
        },
        setPlayerColors(arr) {
            if (Array.isArray(arr) && arr.length) {
                this.playerColors = arr
            }
        },
    },
    persist: true,
})
