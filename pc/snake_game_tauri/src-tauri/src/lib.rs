use btleplug::api::{
    Central, Characteristic, Manager as _, Peripheral as _, ScanFilter, WriteType,
};
use btleplug::platform::{Manager, Peripheral};
use futures::stream::StreamExt;
use once_cell::sync::Lazy;
use std::collections::HashMap;
use std::sync::Arc;
use tauri::Emitter;
use tokio::sync::Mutex;
use tokio::task::JoinHandle;
use uuid::Uuid;

// BLE UUID定义
const SERVICE_UUID: &str = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
const CHAR_UUID_TX: &str = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"; // 从设备读取数据
const CHAR_UUID_RX: &str = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"; // 向设备写入数据

// 全局BLE连接管理（device_id -> active session）
static BLE_STATE: Lazy<Arc<Mutex<BleState>>> = Lazy::new(|| {
    Arc::new(Mutex::new(BleState {
        sessions: HashMap::new(),
    }))
});

struct BleState {
    sessions: HashMap<String, BleSession>,
}

struct BleSession {
    peripheral: Peripheral,
    characteristic_rx: Characteristic,
    notify_task: JoinHandle<()>,
}

#[derive(Clone, serde::Serialize)]
struct BleDevice {
    id: String,
    name: String,
}

#[derive(Clone, serde::Serialize)]
struct GameData {
    device_id: String,
    data_type: u8, // 0x01普通信息, 0x02控制类型
    value: u8,     // 具体数据
}

// 扫描BLE设备
#[tauri::command]
async fn scan_ble_devices() -> Result<Vec<BleDevice>, String> {
    let manager = Manager::new().await.map_err(|e| e.to_string())?;
    let adapters = manager.adapters().await.map_err(|e| e.to_string())?;

    let central = adapters.into_iter().next().ok_or("No BLE adapter found")?;

    central
        .start_scan(ScanFilter::default())
        .await
        .map_err(|e| e.to_string())?;
    tokio::time::sleep(tokio::time::Duration::from_secs(3)).await;
    central.stop_scan().await.map_err(|e| e.to_string())?;

    let peripherals = central.peripherals().await.map_err(|e| e.to_string())?;
    let mut devices = Vec::new();

    for peripheral in peripherals {
        if let Ok(Some(properties)) = peripheral.properties().await {
            let device_name = properties
                .local_name
                .unwrap_or_else(|| "Unknown".to_string());

            // 只添加以"Snake_Pad_"开头的设备
            if device_name.starts_with("Snake_Pad_") {
                devices.push(BleDevice {
                    id: peripheral.id().to_string(),
                    name: device_name,
                });
            }
        }
    }

    Ok(devices)
}

// 连接到指定BLE设备
#[tauri::command]
async fn connect_ble_device(device_id: String, app_handle: tauri::AppHandle) -> Result<(), String> {
    println!("尝试连接设备: {}", device_id);

    let manager = Manager::new().await.map_err(|e| {
        let err_msg = format!("创建BLE管理器失败: {}", e);
        println!("{}", err_msg);
        err_msg
    })?;

    let adapters = manager.adapters().await.map_err(|e| {
        let err_msg = format!("获取BLE适配器失败: {}", e);
        println!("{}", err_msg);
        err_msg
    })?;

    let central = adapters.into_iter().next().ok_or_else(|| {
        let err_msg = "未找到BLE适配器";
        println!("{}", err_msg);
        err_msg.to_string()
    })?;

    // 重新扫描以获取最新的设备列表
    println!("重新扫描设备...");
    central
        .start_scan(ScanFilter::default())
        .await
        .map_err(|e| format!("扫描失败: {}", e))?;
    tokio::time::sleep(tokio::time::Duration::from_secs(2)).await;
    central
        .stop_scan()
        .await
        .map_err(|e| format!("停止扫描失败: {}", e))?;

    let peripherals = central.peripherals().await.map_err(|e| {
        let err_msg = format!("获取设备列表失败: {}", e);
        println!("{}", err_msg);
        err_msg
    })?;

    println!("找到 {} 个设备", peripherals.len());
    for p in &peripherals {
        println!("设备ID: {}", p.id());
    }

    let peripheral = peripherals
        .into_iter()
        .find(|p| p.id().to_string() == device_id)
        .ok_or_else(|| {
            let err_msg = format!("未找到指定设备: {}", device_id);
            println!("{}", err_msg);
            err_msg
        })?;

    println!("开始连接设备...");
    peripheral.connect().await.map_err(|e| {
        let err_msg = format!("连接设备失败: {}", e);
        println!("{}", err_msg);
        err_msg
    })?;

    println!("发现服务...");
    peripheral.discover_services().await.map_err(|e| {
        let err_msg = format!("发现服务失败: {}", e);
        println!("{}", err_msg);
        err_msg
    })?;

    let service_uuid = Uuid::parse_str(SERVICE_UUID).map_err(|e| {
        let err_msg = format!("解析服务UUID失败: {}", e);
        println!("{}", err_msg);
        err_msg
    })?;
    let char_tx_uuid = Uuid::parse_str(CHAR_UUID_TX).map_err(|e| {
        let err_msg = format!("解析TX UUID失败: {}", e);
        println!("{}", err_msg);
        err_msg
    })?;
    let char_rx_uuid = Uuid::parse_str(CHAR_UUID_RX).map_err(|e| {
        let err_msg = format!("解析RX UUID失败: {}", e);
        println!("{}", err_msg);
        err_msg
    })?;

    println!("查找特征...");
    let chars = peripheral.characteristics();
    println!("找到 {} 个特征", chars.len());

    for c in &chars {
        println!("特征: UUID={}, Service={}", c.uuid, c.service_uuid);
    }

    let char_tx = chars
        .iter()
        .find(|c| c.uuid == char_tx_uuid && c.service_uuid == service_uuid)
        .ok_or_else(|| {
            let err_msg = format!(
                "未找到TX特征 (uuid: {}, service: {})",
                char_tx_uuid, service_uuid
            );
            println!("{}", err_msg);
            err_msg
        })?
        .clone();

    let char_rx = chars
        .iter()
        .find(|c| c.uuid == char_rx_uuid && c.service_uuid == service_uuid)
        .ok_or_else(|| {
            let err_msg = format!(
                "未找到RX特征 (uuid: {}, service: {})",
                char_rx_uuid, service_uuid
            );
            println!("{}", err_msg);
            err_msg
        })?
        .clone();

    println!("订阅通知...");
    peripheral.subscribe(&char_tx).await.map_err(|e| {
        let err_msg = format!("订阅通知失败: {}", e);
        println!("{}", err_msg);
        err_msg
    })?;

    println!("启动数据接收任务...");
    let device_id_clone = device_id.clone();
    let peripheral_for_task = peripheral.clone();
    // Background task: bridge BLE notifications into Tauri event stream
    let notify_task = tokio::spawn(async move {
        match peripheral_for_task.notifications().await {
            Ok(mut notification_stream) => {
                println!("开始监听BLE数据 for {}...", device_id_clone);
                while let Some(data) = notification_stream.next().await {
                    if data.uuid == char_tx.uuid {
                        let bytes = data.value;
                        if bytes.len() == 3 && bytes[0] == 0xFF {
                            let game_data = GameData {
                                device_id: device_id_clone.clone(),
                                data_type: bytes[1],
                                value: bytes[2],
                            };
                            if let Err(e) = app_handle.emit("ble-data", game_data) {
                                println!("发送事件失败: {}", e);
                            }
                        } else {
                            println!("无效的报文格式: {:?}", bytes);
                        }
                    }
                }
            }
            Err(e) => {
                println!("获取通知流失败({}): {}", device_id_clone, e);
            }
        }
    });

    println!("保存连接状态...");
    let mut state = BLE_STATE.lock().await;
    state.sessions.insert(
        device_id,
        BleSession {
            peripheral,
            characteristic_rx: char_rx,
            notify_task,
        },
    );
    println!("连接成功！");
    Ok(())
}

// 断开BLE连接
#[tauri::command]
async fn disconnect_ble_device(device_id: Option<String>) -> Result<(), String> {
    let sessions: Vec<BleSession> = {
        let mut state = BLE_STATE.lock().await;
        if let Some(id) = device_id {
            state.sessions.remove(&id).into_iter().collect()
        } else {
            state.sessions.drain().map(|(_, v)| v).collect()
        }
    };

    for session in sessions {
        if let Err(e) = session.peripheral.disconnect().await {
            println!("断开连接失败: {}", e);
        }
        session.notify_task.abort();
    }

    Ok(())
}

// 向BLE设备发送数据
#[tauri::command]
async fn send_ble_data(device_id: Option<String>, data_type: u8, value: u8) -> Result<(), String> {
    let (peripheral, char_rx) = {
        let state = BLE_STATE.lock().await;
        let session_opt = if let Some(id) = device_id {
            state.sessions.get(&id)
        } else {
            state.sessions.values().next()
        };
        let session = session_opt.ok_or("Not connected")?;
        (
            session.peripheral.clone(),
            session.characteristic_rx.clone(),
        )
    };

    // 固定三字节帧：0xFF | data_type | value
    let data = vec![0xFF, data_type, value];
    peripheral
        .write(&char_rx, &data, WriteType::WithoutResponse)
        .await
        .map_err(|e| e.to_string())?;

    Ok(())
}

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    tauri::Builder::default()
        .plugin(tauri_plugin_opener::init())
        .invoke_handler(tauri::generate_handler![
            scan_ble_devices,
            connect_ble_device,
            disconnect_ble_device,
            send_ble_data
        ])
        .run(tauri::generate_context!())
        .expect("error while running tauri application");
}
