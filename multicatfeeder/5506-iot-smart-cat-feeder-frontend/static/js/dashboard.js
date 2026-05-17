$(document).ready(async function () {
  await loadBackendData();
  renderDashboard();
});

function renderDashboard() {
  renderSummaryCards();
  renderCatIntakeTable();
  renderLatestRecordsTable();
  renderRecentAlerts();
}

function renderSummaryCards() {
  const todayFeedings = feedingRecords.length;

  const totalIntake = cats.reduce(function (sum, cat) {
    return sum + Number(cat.todayIntakeGrams || 0);
  }, 0);

  const activeAlerts = healthAlerts.filter(function (alert) {
    return alert.status === "Unresolved";
  }).length;

  $("#todayFeedings").text(todayFeedings);
  $("#totalIntake").text(roundOneDecimal(totalIntake) + "g");
  $("#activeAlerts").text(activeAlerts);

  if (deviceStatus.feederOnline) {
    $("#deviceStatus")
      .text("Online")
      .removeClass("text-danger")
      .addClass("text-success");
  } else {
    $("#deviceStatus")
      .text("Offline")
      .removeClass("text-success")
      .addClass("text-danger");
  }
}

function renderCatIntakeTable() {
  const tableBody = $("#catIntakeTable");
  tableBody.empty();

  if (cats.length === 0) {
    tableBody.html(`
      <tr>
        <td colspan="4" class="text-center text-muted">
          No cat status data found.
        </td>
      </tr>
    `);
    return;
  }

  cats.forEach(function (cat) {
    const totalIntake = Number(cat.todayIntakeGrams || 0);

    const progressPercentage = calculateProgressPercentage(
      totalIntake,
      cat.dailyTarget
    );

    const row = `
      <tr>
        <td>
          <strong>🐱 ${cat.name}</strong>
          <div>
            <span class="badge badge-cat">Cat ${cat.id}</span>
          </div>
        </td>

        <td>${cat.rfidTag}</td>

        <td>
          <strong class="text-success">${roundOneDecimal(totalIntake)}g</strong>
        </td>

        <td>
          <div class="intake-progress-wrapper">
            <div class="intake-progress-label">
              <span>${roundOneDecimal(totalIntake)}g / ${cat.dailyTarget}g</span>
              <span class="intake-progress-value">${progressPercentage}%</span>
            </div>

            <div class="intake-progress">
              <div
                class="intake-progress-fill"
                style="width: ${progressPercentage}%"
              ></div>
            </div>
          </div>
        </td>
      </tr>
    `;

    tableBody.append(row);
  });
}

function renderLatestRecordsTable() {
  const tableBody = $("#latestRecordsTable");
  tableBody.empty();

  const latestRecords = feedingRecords.slice(-5).reverse();

  if (latestRecords.length === 0) {
    tableBody.html(`
      <tr>
        <td colspan="3" class="text-center text-muted">
          No completed feeding records found for the selected date.
        </td>
      </tr>
    `);
    return;
  }

  latestRecords.forEach(function (record) {
    const row = `
      <tr>
        <td>
          <strong>🐱 ${record.catName}</strong>
        </td>
        <td>${record.startTime || "-"}</td>
        <td><strong>${record.intakeGrams}g</strong></td>
      </tr>
    `;

    tableBody.append(row);
  });
}

function renderRecentAlerts() {
  const alertContainer = $("#recentAlerts");
  alertContainer.empty();

  if (healthAlerts.length === 0) {
    alertContainer.html(`<p class="text-muted mb-0">No health alerts.</p>`);
    return;
  }

  healthAlerts.forEach(function (alert) {
    const badgeClass = getAlertBadgeClass(alert.level);
    const statusClass = getStatusBadgeClass(alert.status);
    const calloutClass = getAlertCalloutClass(alert.level);
    const titleClass = getAlertTitleClass(alert.level);

    const alertItem = `
      <div class="alert-callout ${calloutClass}">
        <div class="row align-items-center g-3">
          <div class="col-md-2">
            <strong>🐱 ${alert.catName}</strong>
            <div class="mt-1">
              <span class="badge ${badgeClass}">${alert.level}</span>
            </div>
          </div>

          <div class="col-md-6">
            <div class="${titleClass}">${getAlertTitle(alert)}</div>
            <div>${alert.message}</div>
          </div>

          <div class="col-md-3 text-muted">
            Detected: ${alert.createdAt || "-"}
          </div>

          <div class="col-md-1 text-end">
            <span class="badge ${statusClass}">${alert.status}</span>
          </div>
        </div>
      </div>
    `;

    alertContainer.append(alertItem);
  });
}

function calculateProgressPercentage(currentValue, targetValue) {
  if (!targetValue || targetValue <= 0) {
    return 0;
  }

  const percentage = Math.round((currentValue / targetValue) * 100);

  return Math.min(percentage, 100);
}

function getAlertTitle(alert) {
  if (alert.alertType === "over_target") {
    return "Over daily target";
  }

  if (alert.alertType === "very_low_intake") {
    return "Very low intake";
  }

  if (alert.alertType === "unknown_rfid") {
    return "Unknown RFID detected";
  }

  if (alert.level === "High") {
    return "High priority alert";
  }

  if (alert.level === "Medium") {
    return "Feeding pattern warning";
  }

  return "Health notice";
}

function getAlertBadgeClass(level) {
  if (level === "High") {
    return "badge-alert-high";
  }

  if (level === "Medium") {
    return "badge-alert-medium";
  }

  return "badge-alert-low";
}

function getAlertCalloutClass(level) {
  if (level === "High") {
    return "alert-callout-high";
  }

  if (level === "Medium") {
    return "alert-callout-medium";
  }

  return "alert-callout-low";
}

function getAlertTitleClass(level) {
  if (level === "High") {
    return "alert-title-high";
  }

  if (level === "Medium") {
    return "alert-title-medium";
  }

  return "alert-title-low";
}

function getStatusBadgeClass(status) {
  if (status === "Resolved") {
    return "status-resolved";
  }

  return "status-unresolved";
}