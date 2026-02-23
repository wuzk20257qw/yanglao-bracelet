// pages/device/device.js
const app = getApp();

Page({
  data: {
    deviceInfo: null,
    connected: false,
    batteryLevel: 0,
    firmwareVersion: '',
    lastSyncTime: '',
    sosEnabled: true,
    fallDetectionEnabled: true,
    autoUploadEnabled: true
  },

  onLoad() {
    this.loadDeviceInfo();
    this.checkConnection();
    this.startDataSync();
  },

  onUnload() {
    this.stopDataSync();
  },

  // 下拉刷新
  onPullDownRefresh() {
    this.refreshData().then(() => {
      wx.stopPullDownRefresh();
    });
  },

  // 刷新数据
  refreshData() {
    return Promise.all([
      this.loadDeviceInfo(),
      this.checkConnection()
    ]);
  },

  // 加载设备信息
  loadDeviceInfo() {
    const deviceId = wx.getStorageSync('deviceId');
    app.request({
      url: `/device/info/${deviceId}`,
      success: (res) => {
        if (res.code === 200) {
          this.setData({
            deviceInfo: res.data,
            batteryLevel: res.data.batteryLevel,
            firmwareVersion: res.data.firmwareVersion,
            lastSyncTime: res.data.lastSyncTime
          });
        }
      }
    });
  },

  // 检查连接状态
  checkConnection() {
    const deviceId = wx.getStorageSync('deviceId');
    wx.getBLEDeviceState({
      success: (res) => {
        this.setData({ connected: res.connected });
      }
    });
  },

  // 启动数据同步
  startDataSync() {
    this.dataSyncTimer = setInterval(() => {
      this.loadDeviceInfo();
    }, 30000); // 每30秒同步一次
  },

  // 停止数据同步
  stopDataSync() {
    if (this.dataSyncTimer) {
      clearInterval(this.dataSyncTimer);
    }
  },

  // 扫描设备
  scanDevices() {
    wx.showLoading({
      title: '扫描设备中...'
    });

    // 启动蓝牙适配器
    wx.openBluetoothAdapter({
      success: () => {
        // 开始扫描
        this.startScan();
      },
      fail: (err) => {
        wx.hideLoading();
        wx.showToast({
          title: '蓝牙未开启',
          icon: 'none'
        });
      }
    });
  },

  // 开始扫描
  startScan() {
    wx.startBluetoothDevicesDiscovery({
      allowDuplicatesKey: false,
      success: () => {
        console.log('开始扫描蓝牙设备');

        // 监听扫描结果
        this.onDeviceFound();
      },
      fail: (err) => {
        console.error('扫描失败', err);
        wx.hideLoading();
        wx.showToast({
          title: '扫描失败',
          icon: 'none'
        });
      }
    });
  },

  // 发现设备
  onDeviceFound() {
    wx.onBluetoothDeviceFound((res) => {
      const devices = res.devices;
      console.log('发现设备', devices);

      // 过滤出手环设备
      const bracelet = devices.find(d =>
        d.name && d.name.includes('Bracelet')
      );

      if (bracelet) {
        // 停止扫描
        this.stopScan();
        wx.hideLoading();

        // 连接设备
        this.connectDevice(bracelet.deviceId);
      }
    });
  },

  // 停止扫描
  stopScan() {
    wx.stopBluetoothDevicesDiscovery({
      success: () => {
        console.log('停止扫描');
      }
    });
  },

  // 连接设备
  connectDevice(deviceId) {
    wx.showLoading({
      title: '连接设备中...'
    });

    wx.createBLEConnection({
      deviceId: deviceId,
      success: () => {
        wx.hideLoading();
        wx.showToast({
          title: '连接成功',
          icon: 'success'
        });

        // 保存设备ID
        wx.setStorageSync('deviceId', deviceId);

        // 重新加载数据
        this.refreshData();
      },
      fail: (err) => {
        wx.hideLoading();
        wx.showToast({
          title: '连接失败',
          icon: 'none'
        });
      }
    });
  },

  // 断开连接
  disconnectDevice() {
    const deviceId = wx.getStorageSync('deviceId');
    wx.closeBLEConnection({
      deviceId: deviceId,
      success: () => {
        wx.showToast({
          title: '已断开连接',
          icon: 'success'
        });
        this.setData({ connected: false });
      }
    });
  },

  // 切换SOS开关
  toggleSOS() {
    const deviceId = wx.getStorageSync('deviceId');
    const enabled = !this.data.sosEnabled;

    app.request({
      url: '/device/config',
      method: 'POST',
      data: {
        deviceId: deviceId,
        config: {
          sosEnabled: enabled
        }
      },
      success: () => {
        this.setData({ sosEnabled: enabled });
        wx.showToast({
          title: enabled ? 'SOS已开启' : 'SOS已关闭',
          icon: 'success'
        });
      }
    });
  },

  // 切换跌倒检测
  toggleFallDetection() {
    const deviceId = wx.getStorageSync('deviceId');
    const enabled = !this.data.fallDetectionEnabled;

    app.request({
      url: '/device/config',
      method: 'POST',
      data: {
        deviceId: deviceId,
        config: {
          fallDetectionEnabled: enabled
        }
      },
      success: () => {
        this.setData({ fallDetectionEnabled: enabled });
        wx.showToast({
          title: enabled ? '跌倒检测已开启' : '跌倒检测已关闭',
          icon: 'success'
        });
      }
    });
  },

  // 切换自动上传
  toggleAutoUpload() {
    const deviceId = wx.getStorageSync('deviceId');
    const enabled = !this.data.autoUploadEnabled;

    app.request({
      url: '/device/config',
      method: 'POST',
      data: {
        deviceId: deviceId,
        config: {
          autoUploadEnabled: enabled
        }
      },
      success: () => {
        this.setData({ autoUploadEnabled: enabled });
        wx.showToast({
          title: enabled ? '自动上传已开启' : '自动上传已关闭',
          icon: 'success'
        });
      }
    });
  },

  // 查看设备详情
  viewDetail() {
    wx.navigateTo({
      url: '/pages/device/detail'
    });
  }
});
