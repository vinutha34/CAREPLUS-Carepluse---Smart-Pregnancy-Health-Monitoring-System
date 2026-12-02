from flask import Flask, render_template_string
import requests
from datetime import datetime

app = Flask(__name__)

# ============================================================
# THINGSPEAK CONFIGURATION
# ============================================================

CHANNEL_ID = "207264"
READ_API_KEY = "RK031ROBSGH89875"

THINGSPEAK_URL = (
    f"https://api.thingspeak.com/channels/"
    f"{CHANNEL_ID}/feeds.json"
)

# ============================================================
# HTML + CSS + JAVASCRIPT
# Everything is inside this single Python file
# ============================================================

HTML = r"""
<!DOCTYPE html>
<html lang="en">

<head>

<meta charset="UTF-8">

<meta name="viewport"
      content="width=device-width, initial-scale=1.0">

<title>Smart Health Monitor</title>

<style>

* {
    box-sizing: border-box;
    margin: 0;
    padding: 0;
}

body {
    font-family: Arial, Helvetica, sans-serif;
    background: linear-gradient(135deg,#eef4ff,#f8fbff);
    color: #1f2937;
}

/* =====================================================
   HEADER
   ===================================================== */

.header {
    background: linear-gradient(135deg,#172554,#2563eb);
    color: white;
    padding: 22px 35px;
    display: flex;
    justify-content: space-between;
    align-items: center;
    box-shadow: 0 5px 20px rgba(0,0,0,.15);
}

.logo-area {
    display: flex;
    align-items: center;
    gap: 15px;
}

.logo {
    width: 55px;
    height: 55px;
    background: white;
    color: #dc2626;
    border-radius: 15px;
    display: flex;
    justify-content: center;
    align-items: center;
    font-size: 30px;
}

.header h1 {
    font-size: 25px;
}

.header p {
    opacity: .8;
    margin-top: 5px;
}

.connection {
    background: #16a34a;
    padding: 10px 18px;
    border-radius: 30px;
    font-weight: bold;
}

/* =====================================================
   MAIN
   ===================================================== */

.container {
    max-width: 1400px;
    margin: auto;
    padding: 30px;
}

/* =====================================================
   TITLE
   ===================================================== */

.page-title {
    margin-bottom: 25px;
}

.page-title h2 {
    font-size: 28px;
}

.page-title p {
    color: #64748b;
    margin-top: 5px;
}

/* =====================================================
   SENSOR CARDS
   ===================================================== */

.cards {
    display: grid;
    grid-template-columns:
        repeat(auto-fit,minmax(230px,1fr));

    gap: 20px;
}

.card {
    background: white;
    border-radius: 18px;
    padding: 22px;
    box-shadow: 0 7px 25px rgba(15,23,42,.08);
    position: relative;
    overflow: hidden;
    transition: .2s;
}

.card:hover {
    transform: translateY(-4px);
}

.card::before {
    content: "";
    position: absolute;
    top: 0;
    left: 0;
    height: 5px;
    width: 100%;
}

.hr::before {
    background: #ef4444;
}

.spo2::before {
    background: #2563eb;
}

.temp::before {
    background: #f97316;
}

.activity::before {
    background: #16a34a;
}

.card-top {
    display: flex;
    justify-content: space-between;
    align-items: center;
}

.symbol {
    width: 55px;
    height: 55px;
    border-radius: 15px;
    display: flex;
    justify-content: center;
    align-items: center;
    font-size: 29px;
}

.hr .symbol {
    background: #fee2e2;
}

.spo2 .symbol {
    background: #dbeafe;
}

.temp .symbol {
    background: #ffedd5;
}

.activity .symbol {
    background: #dcfce7;
}

.label {
    color: #64748b;
    font-size: 14px;
}

.value {
    font-size: 32px;
    font-weight: bold;
    margin-top: 15px;
}

.unit {
    color: #64748b;
    font-size: 14px;
}

/* =====================================================
   STATUS
   ===================================================== */

.status-section {
    margin-top: 25px;
}

.status-card {
    background: white;
    border-radius: 18px;
    padding: 25px;
    box-shadow: 0 7px 25px rgba(15,23,42,.08);
}

.status-normal {
    background: #dcfce7;
    color: #166534;
    border-left: 7px solid #16a34a;
}

.status-abnormal {
    background: #fee2e2;
    color: #991b1b;
    border-left: 7px solid #dc2626;
}

.status-fall {
    background: #fef3c7;
    color: #92400e;
    border-left: 7px solid #f59e0b;
}

.status-title {
    font-size: 20px;
    font-weight: bold;
}

.status-text {
    margin-top: 7px;
}

/* =====================================================
   ACCELERATION
   ===================================================== */

.section-title {
    margin-top: 30px;
    margin-bottom: 15px;
    font-size: 21px;
}

.accel-grid {
    display: grid;
    grid-template-columns:
        repeat(auto-fit,minmax(200px,1fr));

    gap: 20px;
}

.accel-card {
    background: white;
    border-radius: 16px;
    padding: 20px;
    box-shadow: 0 7px 20px rgba(15,23,42,.07);
}

.axis {
    font-size: 14px;
    color: #64748b;
}

.axis-value {
    font-size: 25px;
    font-weight: bold;
    margin-top: 10px;
}

/* =====================================================
   INFORMATION PANEL
   ===================================================== */

.info {
    margin-top: 30px;
    background: white;
    padding: 22px;
    border-radius: 18px;
    box-shadow: 0 7px 20px rgba(15,23,42,.07);
}

.info-grid {
    display: grid;
    grid-template-columns:
        repeat(auto-fit,minmax(220px,1fr));

    gap: 15px;
}

.info-item {
    background: #f8fafc;
    padding: 15px;
    border-radius: 12px;
}

.info-label {
    font-size: 13px;
    color: #64748b;
}

.info-value {
    font-weight: bold;
    margin-top: 5px;
}

/* =====================================================
   FOOTER
   ===================================================== */

.footer {
    text-align: center;
    padding: 25px;
    margin-top: 20px;
    color: #64748b;
}

/* =====================================================
   MOBILE
   ===================================================== */

@media(max-width:600px) {

    .header {
        padding: 18px;
    }

    .header h1 {
        font-size: 19px;
    }

    .connection {
        font-size: 11px;
        padding: 8px 10px;
    }

    .container {
        padding: 18px;
    }

    .value {
        font-size: 27px;
    }

}

</style>

</head>

<body>

<!-- =====================================================
     HEADER
     ===================================================== -->

<div class="header">

    <div class="logo-area">

        <div class="logo">
            ❤️
        </div>

        <div>
            <h1>Smart Health Monitor</h1>
            <p>ESP32 • IoT • ThingSpeak</p>
        </div>

    </div>

    <div class="connection">
        ● LIVE
    </div>

</div>


<div class="container">

<!-- =====================================================
     TITLE
     ===================================================== -->

<div class="page-title">

    <h2>Patient Health Dashboard</h2>

    <p>
        Real-time health parameters from ESP32
    </p>

</div>


<!-- =====================================================
     SENSOR CARDS
     ===================================================== -->

<div class="cards">


    <!-- HEART RATE -->

    <div class="card hr">

        <div class="card-top">

            <div>
                <div class="label">
                    Heart Rate
                </div>

                <div class="value">
                    {{ hr }}
                </div>

                <div class="unit">
                    BPM
                </div>
            </div>

            <div class="symbol">
                ❤️
            </div>

        </div>

    </div>


    <!-- SPO2 -->

    <div class="card spo2">

        <div class="card-top">

            <div>
                <div class="label">
                    Blood Oxygen
                </div>

                <div class="value">
                    {{ spo2 }}
                </div>

                <div class="unit">
                    SpO₂ %
                </div>
            </div>

            <div class="symbol">
                🫁
            </div>

        </div>

    </div>


    <!-- TEMPERATURE -->

    <div class="card temp">

        <div class="card-top">

            <div>
                <div class="label">
                    Temperature
                </div>

                <div class="value">
                    {{ temp }}
                </div>

                <div class="unit">
                    °C
                </div>

            </div>

            <div class="symbol">
                🌡️
            </div>

        </div>

    </div>


    <!-- ACTIVITY -->

    <div class="card activity">

        <div class="card-top">

            <div>

                <div class="label">
                    Activity
                </div>

                <div class="value"
                     style="font-size:25px">

                    {{ activity }}

                </div>

                <div class="unit">
                    MPU6050
                </div>

            </div>

            <div class="symbol">
                🚶
            </div>

        </div>

    </div>

</div>


<!-- =====================================================
     STATUS
     ===================================================== -->

<h3 class="section-title">
    🩺 Health Status
</h3>

{% if status == 2 or status == 3 %}

<div class="status-card status-fall">

    <div class="status-title">
        🚨 FALL DETECTED
    </div>

    <div class="status-text">
        Immediate attention may be required.
    </div>

</div>

{% elif status == 1 %}

<div class="status-card status-abnormal">

    <div class="status-title">
        ⚠️ ABNORMAL HEALTH CONDITION
    </div>

    <div class="status-text">
        One or more monitored parameters require attention.
    </div>

</div>

{% else %}

<div class="status-card status-normal">

    <div class="status-title">
        ✅ HEALTH STATUS NORMAL
    </div>

    <div class="status-text">
        Current monitored parameters are within configured limits.
    </div>

</div>

{% endif %}


<!-- =====================================================
     ACCELERATION
     ===================================================== -->

<h3 class="section-title">
    📐 Motion & Acceleration
</h3>

<div class="accel-grid">

    <div class="accel-card">

        <div class="axis">
            X Axis
        </div>

        <div class="axis-value">
            {{ ax }} m/s²
        </div>

    </div>


    <div class="accel-card">

        <div class="axis">
            Y Axis
        </div>

        <div class="axis-value">
            {{ ay }} m/s²
        </div>

    </div>


    <div class="accel-card">

        <div class="axis">
            Z Axis
        </div>

        <div class="axis-value">
            {{ az }} m/s²
        </div>

    </div>

</div>


<!-- =====================================================
     SYSTEM INFORMATION
     ===================================================== -->

<h3 class="section-title">
    📡 System Information
</h3>

<div class="info">

    <div class="info-grid">

        <div class="info-item">

            <div class="info-label">
                ThingSpeak Channel
            </div>

            <div class="info-value">
                {{ channel }}
            </div>

        </div>


        <div class="info-item">

            <div class="info-label">
                Last Update
            </div>

            <div class="info-value">
                {{ updated }}
            </div>

        </div>


        <div class="info-item">

            <div class="info-label">
                Activity Code
            </div>

            <div class="info-value">
                {{ activity_code }}
            </div>

        </div>


        <div class="info-item">

            <div class="info-label">
                Status Code
            </div>

            <div class="info-value">
                {{ status }}
            </div>

        </div>

    </div>

</div>


</div>


<div class="footer">

    Smart Health Monitoring System |
    ESP32 + MAX30105 + MPU6050 + ThingSpeak

</div>


<!-- =====================================================
     AUTO REFRESH
     ===================================================== -->

<script>

setTimeout(function()
{
    location.reload();

}, 10000);

</script>


</body>

</html>
"""


# ============================================================
# THINGSPEAK DATA
# ============================================================

def get_thingspeak_data():

    params = {
        "api_key": READ_API_KEY,
        "results": 1
    }

    try:

        response = requests.get(
            THINGSPEAK_URL,
            params=params,
            timeout=8
        )

        response.raise_for_status()

        data = response.json()

        feeds = data.get("feeds", [])

        if not feeds:

            return None

        return feeds[-1]

    except Exception as e:

        print("ThingSpeak Error:", e)

        return None


# ============================================================
# DASHBOARD
# ============================================================

@app.route("/")
def dashboard():

    feed = get_thingspeak_data()

    if feed is None:

        return """
        <html>
        <body style="
            font-family:Arial;
            text-align:center;
            padding:100px;
            background:#f1f5f9;">

            <h1>⚠️ ThingSpeak Data Unavailable</h1>

            <p>
            Unable to fetch the latest sensor data.
            </p>

            <p>
            Check your Wi-Fi, ThingSpeak channel,
            API key and internet connection.
            </p>

            <br>

            <a href="/">
                🔄 Retry
            </a>

        </body>
        </html>
        """

    # ========================================================
    # GET FIELDS
    # ========================================================

    hr = feed.get("field1") or "0"

    spo2 = feed.get("field2") or "0"

    temp = feed.get("field3") or "0"

    activity_code = feed.get("field4") or "1"

    ax = feed.get("field5") or "0"

    ay = feed.get("field6") or "0"

    az = feed.get("field7") or "0"

    status = feed.get("field8") or "0"


    # ========================================================
    # ACTIVITY
    # ========================================================

    activity_map = {

        "1": "Resting",

        "2": "Standing",

        "3": "Sitting",

        "4": "Walking",

        "5": "Lying"

    }

    activity = activity_map.get(
        str(activity_code),
        "Unknown"
    )


    # ========================================================
    # FORMAT VALUES
    # ========================================================

    try:
        hr = int(float(hr))
    except:
        hr = 0

    try:
        spo2 = int(float(spo2))
    except:
        spo2 = 0

    try:
        temp = f"{float(temp):.1f}"
    except:
        temp = "0.0"

    try:
        ax = f"{float(ax):.2f}"
        ay = f"{float(ay):.2f}"
        az = f"{float(az):.2f}"
    except:
        ax = ay = az = "0.00"


    # ========================================================
    # STATUS
    # ========================================================

    try:
        status = int(float(status))
    except:
        status = 0


    # ========================================================
    # THINGSPEAK TIMESTAMP
    # ========================================================

    updated = feed.get(
        "created_at",
        "Unknown"
    )

    try:

        dt = datetime.fromisoformat(
            updated.replace("Z", "+00:00")
        )

        updated = dt.strftime(
            "%d-%m-%Y %H:%M:%S"
        )

    except:

        pass


    # ========================================================
    # RENDER
    # ========================================================

    return render_template_string(

        HTML,

        hr=hr,

        spo2=spo2,

        temp=temp,

        activity=activity,

        activity_code=activity_code,

        ax=ax,

        ay=ay,

        az=az,

        status=status,

        channel=CHANNEL_ID,

        updated=updated
    )


# ============================================================
# RUN
# ============================================================

if __name__ == "__main__":

    print()
    print("====================================")
    print(" SMART HEALTH MONITOR")
    print(" Flask + ThingSpeak")
    print("====================================")
    print()
    print("Dashboard:")
    print("http://127.0.0.1:5000")
    print()

    app.run(
        host="0.0.0.0",
        port=5000,
        debug=False
    )
