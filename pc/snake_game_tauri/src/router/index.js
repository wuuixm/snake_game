import { createRouter, createWebHistory } from 'vue-router'
import Menu from '../views/Menu.vue'
import Game from '../views/Game.vue'

const routes = [
    {
        path: '/',
        name: 'Menu',
        component: Menu
    },
    {
        path: '/game',
        name: 'Game',
        component: Game
    }
]

const router = createRouter({
    history: createWebHistory(),
    routes
})

export default router