
const API_URL = "http://127.0.0.1:8000/api/machine";

const MEASUREMENTS_URL =
    "http://127.0.0.1:8000/api/measurements?limit=20";

const ALERTS_URL =
    "http://127.0.0.1:8000/api/alerts?limit=20";

const STATISTICS_URL =
    "http://127.0.0.1:8000/api/statistics";


// STATUS LABELS

const statusLabels = {
    NORMAL: "Normal",
    WARNING: "Avertissement",
    IMBALANCE: "Déséquilibre",
    OVERLOAD: "Surcharge"
};


// PAGE NAVIGATION

const navigationButtons = document.querySelectorAll(".nav-link");
const pages = document.querySelectorAll(".page");

const pageTitles = {
    dashboard: {
        title: "Dashboard",
        subtitle: "Surveillance en temps réel de la machine"
    },

    history: {
        title: "Historique",
        subtitle: "Historique des mesures enregistrées"
    },

    alerts: {
        title: "Alertes",
        subtitle: "Suivi des événements et des alertes"
    },

    statistics: {
        title: "Statistiques",
        subtitle: "Statistiques et performance de la machine"
    }
};


navigationButtons.forEach(button => {

    button.addEventListener("click", () => {

        const selectedPage = button.dataset.page;

        navigationButtons.forEach(item =>
            item.classList.remove("active")
        );

        button.classList.add("active");

        pages.forEach(page =>
            page.classList.remove("active")
        );

        const targetPage = document.getElementById(selectedPage);

        if (!targetPage || !pageTitles[selectedPage]) {
            console.error("Page not found:", selectedPage);
            return;
        }

        targetPage.classList.add("active");

        document.getElementById("pageTitle").textContent =
            pageTitles[selectedPage].title;

        document.getElementById("pageSubtitle").textContent =
            pageTitles[selectedPage].subtitle;


        // Update selected page data

        if (selectedPage === "history") {
            updateMeasurementsHistory();
        }

        if (selectedPage === "alerts") {
            updateAlertsHistory();
        }

        if (selectedPage === "statistics") {
            updateStatistics();
        }

    });

});


// CHART CONFIGURATION

const labels = [];
const temperatures = [];
const vibrations = [];

const chartOptions = {
    responsive: true,
    maintainAspectRatio: false,
    animation: false,

    scales: {
        x: {
            ticks: {
                color: "#9caec4",
                maxTicksLimit: 6
            },
            grid: {
                color: "#2c3b50"
            }
        },

        y: {
            beginAtZero: true,
            ticks: {
                color: "#9caec4"
            },
            grid: {
                color: "#2c3b50"
            }
        }
    },

    plugins: {
        legend: {
            labels: {
                color: "#ffffff"
            }
        }
    }
};


// TEMPERATURE CHART

const temperatureChart = new Chart(
    document.getElementById("temperatureChart"),
    {
        type: "line",

        data: {
            labels: labels,

            datasets: [{
                label: "Température",
                data: temperatures,
                borderColor: "#f59e0b",
                backgroundColor: "#f59e0b22",
                fill: true,
                tension: 0.3
            }]
        },

        options: chartOptions
    }
);


// VIBRATION CHART

const vibrationChart = new Chart(
    document.getElementById("vibrationChart"),
    {
        type: "line",

        data: {
            labels: labels,

            datasets: [{
                label: "Vibrations",
                data: vibrations,
                borderColor: "#38bdf8",
                backgroundColor: "#38bdf822",
                fill: true,
                tension: 0.3
            }]
        },

        options: chartOptions
    }
);


// HELPER FUNCTIONS

function escapeHTML(value) {

    return String(value ?? "").replace(/[&<>"']/g, char => ({
        "&": "&amp;",
        "<": "&lt;",
        ">": "&gt;",
        '"': "&quot;",
        "'": "&#039;"
    })[char]);

}


function formatDate(timestamp) {

    return new Date(timestamp).toLocaleString("fr-FR");

}


function createStatusBadge(status) {

    const label = statusLabels[status] || status;

    return `
        <span class="state-badge ${escapeHTML(status)}">
            ${escapeHTML(label)}
        </span>
    `;

}


// UPDATE LIVE DASHBOARD

async function updateDashboard() {

    const connection = document.getElementById("connection");
    const statusElement = document.getElementById("status");

    try {

        const response = await fetch(API_URL);

        if (!response.ok) {
            throw new Error("Backend API error");
        }

        const data = await response.json();

        if (!data) {
            throw new Error("No machine data available");
        }


        document.getElementById("temperature").textContent =
            data.temperature;

        document.getElementById("vibration").textContent =
            data.vibration;

        document.getElementById("current").textContent =
            data.current;

        document.getElementById("rpm").textContent =
            data.rpm;


        statusElement.textContent =
            "État : " + (statusLabels[data.status] || data.status);

        statusElement.className = "status " + data.status;


        document.getElementById("dataSource").textContent =
            "Source : " + data.data_source;


        // Update charts

        const time = new Date(data.timestamp)
            .toLocaleTimeString("fr-FR");

        labels.push(time);

        temperatures.push(data.temperature);
        vibrations.push(data.vibration);


        if (labels.length > 20) {

            labels.shift();
            temperatures.shift();
            vibrations.shift();

        }


        temperatureChart.update();
        vibrationChart.update();


        connection.textContent =
            "Backend connecté | Dernière mise à jour : " +
            new Date().toLocaleTimeString("fr-FR");


    } catch (error) {

        connection.textContent =
            "Erreur de connexion au backend.";

        console.error(error);

    }

}


// MEASUREMENTS HISTORY

async function updateMeasurementsHistory() {

    const table = document.getElementById("measurementsTable");

    try {

        const response = await fetch(MEASUREMENTS_URL);

        if (!response.ok) {
            throw new Error("Measurements API error");
        }

        const measurements = await response.json();


        if (measurements.length === 0) {

            table.innerHTML = `
                <tr>
                    <td colspan="6">Aucune mesure disponible</td>
                </tr>
            `;

            return;

        }


        table.innerHTML = measurements.slice().reverse().map(item => `

            <tr>

                <td>${escapeHTML(formatDate(item.timestamp))}</td>

                <td>${escapeHTML(item.temperature)} °C</td>

                <td>${escapeHTML(item.vibration)} g</td>

                <td>${escapeHTML(item.current)} A</td>

                <td>${escapeHTML(item.rpm)}</td>

                <td>${createStatusBadge(item.status)}</td>

            </tr>

        `).join("");


    } catch (error) {

        table.innerHTML = `
            <tr>
                <td colspan="6">Erreur de chargement</td>
            </tr>
        `;

        console.error(error);

    }

}


// ALERTS HISTORY

async function updateAlertsHistory() {

    const table = document.getElementById("alertsTable");

    try {

        const response = await fetch(ALERTS_URL);

        if (!response.ok) {
            throw new Error("Alerts API error");
        }

        const alerts = await response.json();


        if (alerts.length === 0) {

            table.innerHTML = `
                <tr>
                    <td colspan="3">Aucune alerte enregistrée</td>
                </tr>
            `;

            return;

        }


        table.innerHTML = alerts.map(alert => `

            <tr>

                <td>${escapeHTML(formatDate(alert.timestamp))}</td>

                <td>${createStatusBadge(alert.status)}</td>

                <td>${escapeHTML(alert.message)}</td>

            </tr>

        `).join("");


    } catch (error) {

        table.innerHTML = `
            <tr>
                <td colspan="3">Erreur de chargement</td>
            </tr>
        `;

        console.error(error);

    }

}


// STATISTICS PAGE

async function updateStatistics() {

    try {

        const response = await fetch(STATISTICS_URL);

        if (!response.ok) {
            throw new Error("Statistics API error");
        }

        const data = await response.json();


        // Total measurements

        document.getElementById("statTotalMeasurements").textContent =
            data.total_measurements;


        // Total alerts

        document.getElementById("statTotalAlerts").textContent =
            data.total_alerts;


        // Current machine status

        const currentStatus =
            statusLabels[data.current_status] || data.current_status;

        document.getElementById("statCurrentStatus").textContent =
            currentStatus;


        // Last alert

        const lastAlert = data.last_alert;

        if (lastAlert) {

            const lastAlertStatus =
                statusLabels[lastAlert.status] || lastAlert.status;

            document.getElementById("statLastAlert").textContent =
                lastAlertStatus;

            document.getElementById("statLastAlertMessage").textContent =
                lastAlert.message;

            document.getElementById("statLastAlertDate").textContent =
                "Date : " + formatDate(lastAlert.timestamp);

        } else {

            document.getElementById("statLastAlert").textContent =
                "Aucune";

            document.getElementById("statLastAlertMessage").textContent =
                "Aucune alerte enregistrée.";

            document.getElementById("statLastAlertDate").textContent =
                "";

        }


    } catch (error) {

        console.error("Statistics error:", error);

        document.getElementById("statLastAlertMessage").textContent =
            "Erreur de chargement des statistiques.";

    }

}


// AUTOMATIC UPDATES

updateDashboard();

updateMeasurementsHistory();

updateAlertsHistory();

updateStatistics();


setInterval(updateDashboard, 2000);

setInterval(updateMeasurementsHistory, 5000);

setInterval(updateAlertsHistory, 5000);

setInterval(updateStatistics, 5000);
