# 🌐 DrinkFlow — Web IoT Dashboard

Interactive, Real-time Beverage Dispenser Monitoring & Point-of-Sale (POS) Management Dashboard built with vanilla HTML5, CSS3, JavaScript, Chart.js, and MQTT over WebSockets.

---

## ✨ Features

- **⚡ Real-time Telemetry:** Instant display of dispensing events from ESP32 via MQTT over secure WebSockets (`wss://`).
- **📊 Business Analytics:** Automated daily/weekly/monthly revenue and liquid volume consumption charts using Chart.js.
- **⚙️ Remote Machine Control:** Push preset cup size volumes (S, M, L) dynamically to ESP32 over the cloud (`drink/config`).
- **👥 Role-Based Access Control (RBAC):**
  - **Shop Owner (Admin):** Full permissions (Settings, Pricing, User Management, Reports).
  - **Manager:** Access to operational dashboards and statistics.
  - **Staff:** Cashier and dispensing monitor view.
- **🧪 Built-in Simulation & Demo Mode:** Inject historical 30-day telemetry or simulate live pours without physical hardware.

---

## 🚀 Quick Start (Local)

1. Simply double-click `index.html` to open it in any modern browser (Chrome, Edge, Firefox, Safari).
2. Default Accounts for testing:
   - **Chủ cửa hàng (Admin):** Username: `admin` | Password: `Admin@123`
   - **Quản lý (Manager):** Username: `quanly` | Password: `Mgr@123`
   - **Nhân viên (Staff):** Username: `nhanvien` | Password: `Staff@123`

---

## ☁️ Deploy to GitHub Pages (Free Hosting)

1. Push this repository to GitHub.
2. Go to **Repository Settings** -> **Pages**.
3. Under **Build and deployment** -> **Branch**, select `main` (or `master`) and directory `/web-dashboard` (or `/root` if using GitHub Actions).
4. Click **Save**. Your dashboard will be live at:
   ```
   https://<your-username>.github.io/<repository-name>/web-dashboard/
   ```

---

## 🔌 MQTT Architecture

```
[ ESP32 Hardware ] ---> (drink/report) ---> [ HiveMQ Cloud Broker ] ---> (WSS:8884) ---> [ Web Dashboard ]
[ ESP32 Hardware ] <--- (drink/config) <--- [ HiveMQ Cloud Broker ] <--- (WSS:8884) <--- [ Web Dashboard ]
```
