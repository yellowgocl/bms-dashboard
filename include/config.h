#ifndef CONFIG_H
#define CONFIG_H

/* ant-bms-dashboard 組態宏（include/config.h）
 *
 * DATA_SOURCE_URL：後端 WebSocket / JSON 資料來源地址。
 *   可透過環境變數 DATA_SOURCE_URL 執行時切換，無需重新編譯（計畫決議 Q5）。
 *   預設值：ws://127.0.0.1:8765（本地 Mock Server，tools/mock_server/mock_bms_server.py）。
 *   pc_sim 與 ESP32 實機共用此設定；provider 層讀取後供 UI 層消費。
 */
#ifndef DATA_SOURCE_URL
#define DATA_SOURCE_URL "ws://127.0.0.1:8765"
#endif

/* 電池組串數上限。與 BmsData 固定陣列 float cell[24] 對應（docs/01-PRD.md §3.2、Q3 決議）。
 * 實際串數由 cellCount 記錄（16S / 20S / 24S）；cellCount 以外的 cell[] 條目
 * 不寫入、不讀取、不顯示（無堆分配）。
 */
#define BMS_MAX_CELLS 24

#endif /* CONFIG_H */
