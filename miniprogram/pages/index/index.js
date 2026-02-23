// pages/index/index.js
const app = getApp();

Page({
  data: {
    elderInfo: null,
    latestHealth: null,
    todaySteps: 0,
    batteryLevel: 0,
    sosActive: false,
    messages: []
  },

  onLoad() {
    this.loadElderInfo();
    this.loadLatestHealth();
    this.loadTodaySteps();
    this.loadBatteryLevel();
    this.loadMessages();
  },

  onShow() {
    this.refreshData();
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
      this.loadLatestHealth(),
      this.loadTodaySteps(),
      this.loadBatteryLevel()
    ]);
  },

  // 加载老人信息
  loadElderInfo() {
    const elderId = wx.getStorageSync('elderId');
    app.request({
      url: `/elder/info/${elderId}`,
      success: (res) => {
        if (res.code === 200) {
          this.setData({ elderInfo: res.data });
        }
      }
    });
  },

  // 加载最新健康数据
  loadLatestHealth() {
    const elderId = wx.getStorageSync('elderId');
    app.request({
      url: `/health/latest/${elderId}`,
      success: (res) => {
        if (res.code === 200) {
          this.setData({ latestHealth: res.data });
        }
      }
    });
  },

  // 加载今日步数
  loadTodaySteps() {
    const deviceId = wx.getStorageSync('deviceId');
    app.request({
      url: `/device/steps/${deviceId}`,
      success: (res) => {
        if (res.code === 200) {
          this.setData({ todaySteps: res.data.steps });
        }
      }
    });
  },

  // 加载电量信息
  loadBatteryLevel() {
    const deviceId = wx.getStorageSync('deviceId');
    app.request({
      url: `/device/battery/${deviceId}`,
      success: (res) => {
        if (res.code === 200) {
          this.setData({ batteryLevel: res.data.level });
        }
      }
    });
  },

  // 加载消息
  loadMessages() {
    const elderId = wx.getStorageSync('elderId');
    app.request({
      url: `/message/list/${elderId}`,
      data: { limit: 5 },
      success: (res) => {
        if (res.code === 200) {
          this.setData({ messages: res.data });
        }
      }
    });
  },

  // 查看健康详情
  viewHealthDetail() {
    wx.navigateTo({
      url: '/pages/health/health'
    });
  },

  // 查看消息
  viewMessages() {
    wx.switchTab({
      url: '/pages/message/message'
    });
  },

  // 发送消息
  sendMessage() {
    wx.navigateTo({
      url: '/pages/message/send'
    });
  },

  // 查看设备信息
  viewDevice() {
    wx.switchTab({
      url: '/pages/device/device'
    });
  },

  // 设置
  viewSettings() {
    wx.switchTab({
      url: '/pages/settings/settings'
    });
  }
});
