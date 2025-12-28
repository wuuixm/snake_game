import { defineStore } from 'pinia'
import { invoke } from '@tauri-apps/api/core'
import { listen } from '@tauri-apps/api/event'

export const useBluetoothStore = defineStore('bluetooth', {
    state: () => ({
        devices: [],
        isScanning: false,
        gameSpeed: 150,  // 游戏速度(毫秒)
        unlistenBle: null,     // 事件监听器句柄
        // sessions: { [deviceId]: { device, lastData, gameState: { direction, control } } }
        sessions: {},
    }),

    getters: {
        connectedIds: (state) => Object.keys(state.sessions),
        isConnected: (state) => Object.keys(state.sessions).length > 0,
        connectedDevices: (state) => Object.values(state.sessions).map((s) => s.device),
    },

    actions: {
        // 扫描BLE设备
        async scanDevices() {
            try {
                this.isScanning = true
                this.devices = await invoke('scan_ble_devices')
            } catch (error) {
                throw error
            } finally {
                this.isScanning = false
            }
        },

        // 连接设备
        async connectDevice(deviceId) {
            try {
                await invoke('connect_ble_device', { deviceId })
                const device = this.devices.find(d => d.id === deviceId) || { id: deviceId, name: 'Unknown' }
                this.sessions[deviceId] = {
                    device,
                    lastData: null,
                    gameState: { direction: null, control: null },
                }
            } catch (error) {
                throw error
            }
        },

        // 断开连接
        async disconnectDevice(deviceId = null) {
            try {
                if (this.unlistenBle) {
                    try { this.unlistenBle(); } catch (_) { }
                    this.unlistenBle = null
                }
                await invoke('disconnect_ble_device', { deviceId })
                if (deviceId) {
                    delete this.sessions[deviceId]
                } else {
                    this.sessions = {}
                }
            } catch (error) {
                throw error
            }
        },

        // 发送数据到BLE设备
        async sendData(deviceId, dataType, value) {
            try {
                await invoke('send_ble_data', { deviceId, dataType, value })
            } catch (error) {
                throw error
            }
        },

        // 设置数据监听器（事件方式）
        async setupDataListener() {
            return this.ensureBleListener()
        },

        // 同步式门闸：确保监听器已注册
        async ensureBleListener() {
            if (this.unlistenBle) {
                return
            }
            try {
                const self = this
                // Bridge native BLE事件 -> 本地会话状态
                this.unlistenBle = await listen('ble-data', (event) => {
                    const data = event.payload
                    self.parseGameData(data)
                })
            } catch (error) {
                throw error
            }
        },

        // 轮询机制已移除，采用事件模型

        // 解析游戏数据
        parseGameData(data) {
            const deviceId = data.device_id || 'unknown'
            if (!this.sessions[deviceId]) {
                this.sessions[deviceId] = {
                    device: { id: deviceId, name: deviceId },
                    lastData: null,
                    gameState: { direction: null, control: null },
                }
            }

            this.sessions[deviceId].lastData = data

            if (data.data_type === 0x01) {
                let direction = null
                switch (data.value) {
                    case 0x01: direction = 'up'; break
                    case 0x02: direction = 'down'; break
                    case 0x03: direction = 'left'; break
                    case 0x04: direction = 'right'; break
                }
                if (direction) {
                    this.setDirection(deviceId, direction)
                }
            } else if (data.data_type === 0x02) {
                let control = null
                switch (data.value) {
                    case 0x01:
                        control = 'ready'
                        break
                    case 0x02:
                        control = 'quit'
                        break
                }
                if (control) {
                    this.setControl(deviceId, control)
                }
            }
        },

        // 设置方向
        setDirection(deviceId, direction) {
            const session = this.sessions[deviceId]
            if (!session) return
            session.gameState.direction = direction
        },

        // 设置控制
        setControl(deviceId, control) {
            const session = this.sessions[deviceId]
            if (!session) return
            session.gameState.control = control
        },

        // 重置游戏状态
        resetGameState(deviceId = null) {
            if (deviceId) {
                if (this.sessions[deviceId]) {
                    this.sessions[deviceId].gameState.direction = null
                    this.sessions[deviceId].gameState.control = null
                }
            } else {
                // 仅清除游戏相关输入，不清理连接本身
                Object.keys(this.sessions).forEach(id => {
                    this.sessions[id].gameState.direction = null
                    this.sessions[id].gameState.control = null
                })
            }
        }
    },

})
