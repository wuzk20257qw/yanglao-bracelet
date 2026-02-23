// api/device.js - 手环设备相关API
const request = require('../utils/request');

/**
 * 获取设备配置
 */
function getDeviceConfig(elderId) {
  return request.get({
    url: `/device/config/${elderId}`,
    showLoading: true
  });
}

/**
 * 发送SOS告警
 */
function sendSOS(data) {
  return request.post({
    url: '/device/sos',
    data: data,
    showLoading: false // SOS需要快速发送，不显示loading
  });
}

/**
 * 发送跌倒告警
 */
function sendFallAlarm(data) {
  return request.post({
    url: '/device/fall',
    data: data,
    showLoading: false
  });
}

/**
 * 上传健康数据
 */
function uploadHealthData(data) {
  return request.post({
    url: '/device/health-data',
    data: data,
    showLoading: false
  });
}

/**
 * 批量上传健康数据
 */
function batchUploadHealthData(dataList) {
  return request.post({
    url: '/device/health-data/batch',
    data: dataList,
    showLoading: false
  });
}

/**
 * 确认用药
 */
function confirmMedication(data) {
  return request.post({
    url: '/device/medication-confirm',
    data: data,
    showLoading: true
  });
}

/**
 * 上传设备位置
 */
function uploadLocation(data) {
  return request.post({
    url: '/device/location',
    data: data,
    showLoading: false
  });
}

/**
 * 发送设备心跳
 */
function sendHeartbeat(deviceId, batteryLevel) {
  return request.post({
    url: `/device/heartbeat?deviceId=${deviceId}&batteryLevel=${batteryLevel}`,
    showLoading: false
  });
}

/**
 * 发送生命体征异常告警
 */
function sendVitalAbnormal(data) {
  return request.post({
    url: '/device/vital-abnormal',
    data: data,
    showLoading: false
  });
}

module.exports = {
  getDeviceConfig,
  sendSOS,
  sendFallAlarm,
  uploadHealthData,
  batchUploadHealthData,
  confirmMedication,
  uploadLocation,
  sendHeartbeat,
  sendVitalAbnormal
};
