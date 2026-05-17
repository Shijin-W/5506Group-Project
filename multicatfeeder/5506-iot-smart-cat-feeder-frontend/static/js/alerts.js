$(document).ready(async function () {
  await loadBackendData();

  renderAlertsPage();

  $("#alertStatusFilter").on("change", function () {
    renderAlertsPage();
  });

  $("#alertLevelFilter").on("change", function () {
    renderAlertsPage();
  });

  $("#resetAlertFiltersBtn").on("click", function () {
    $("#alertStatusFilter").val("all");
    $("#alertLevelFilter").val("all");
    renderAlertsPage();
  });
});

function renderAlertsPage() {
  const filteredAlerts = getFilteredAlerts();

  renderAlertSummary();
  renderAlertCards(filteredAlerts);
  renderAlertsTable(filteredAlerts);
}

function getFilteredAlerts() {
  const selectedStatus = $("#alertStatusFilter").val();
  const selectedLevel = $("#alertLevelFilter").val();

  let filteredAlerts = healthAlerts;

  if (selectedStatus !== "all") {
    filteredAlerts = filteredAlerts.filter(function (alert) {
      return alert.status === selectedStatus;
    });
  }

  if (selectedLevel !== "all") {
    filteredAlerts = filteredAlerts.filter(function (alert) {
      return alert.level === selectedLevel;
    });
  }

  return filteredAlerts;
}

function renderAlertSummary() {
  const totalAlerts = healthAlerts.length;

  const unresolvedAlerts = healthAlerts.filter(function (alert) {
    return alert.status === "Unresolved";
  }).length;

  const resolvedAlerts = healthAlerts.filter(function (alert) {
    return alert.status === "Resolved";
  }).length;

  const highAlerts = healthAlerts.filter(function (alert) {
    return alert.level === "High";
  }).length;

  $("#totalAlerts").text(totalAlerts);
  $("#unresolvedAlerts").text(unresolvedAlerts);
  $("#resolvedAlerts").text(resolvedAlerts);
  $("#highAlerts").text(highAlerts);
}

function renderAlertCards(alerts) {
  const container = $("#alertsContainer");
  container.empty();

  if (alerts.length === 0) {
    container.html(`
      <p class="text-muted mb-0">
        No health alerts match the selected filters.
      </p>
    `);

    return;
  }

  alerts.forEach(function (alert) {
    const badgeClass = getAlertBadgeClass(alert.level);
    const statusClass = getStatusBadgeClass(alert.status);
    const calloutClass = getAlertCalloutClass(alert.level);
    const titleClass = getAlertTitleClass(alert.level);
    const actionButton = getAlertActionButton(alert);

    const alertCard = `
      <div class="alert-callout ${calloutClass}">
        <div class="row align-items-center g-3">
          <div class="col-md-2">
            <strong>🐱 ${alert.catName}</strong>
            <div class="mt-1">
              <span class="badge ${badgeClass}">${alert.level}</span>
            </div>
          </div>

          <div class="col-md-5">
            <div class="${titleClass}">
              ${getAlertTitle(alert)}
            </div>

            <div>
              ${alert.message}
            </div>
          </div>

          <div class="col-md-2">
            <div class="text-muted small">Detected</div>
            <div>${alert.createdAt || "-"}</div>
          </div>

          <div class="col-md-1">
            <div class="text-muted small">Status</div>
            <span class="badge ${statusClass}">${alert.status}</span>
          </div>

          <div class="col-md-2 text-end">
            ${actionButton}
          </div>
        </div>
      </div>
    `;

    container.append(alertCard);
  });

  $(".resolve-alert-btn").on("click", function () {
    const alertId = String($(this).data("id"));
    resolveAlert(alertId);
  });
}

function renderAlertsTable(alerts) {
  const tableBody = $("#alertsTable");
  tableBody.empty();

  if (alerts.length === 0) {
    tableBody.html(`
      <tr>
        <td colspan="6" class="text-center text-muted">
          No health alerts found.
        </td>
      </tr>
    `);

    return;
  }

  alerts.forEach(function (alert) {
    const badgeClass = getAlertBadgeClass(alert.level);
    const statusClass = getStatusBadgeClass(alert.status);

    const row = `
      <tr>
        <td>${alert.id}</td>
        <td><strong>🐱 ${alert.catName}</strong></td>
        <td><span class="badge ${badgeClass}">${alert.level}</span></td>
        <td>${alert.message}</td>
        <td>${alert.createdAt || "-"}</td>
        <td><span class="badge ${statusClass}">${alert.status}</span></td>
      </tr>
    `;

    tableBody.append(row);
  });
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

  if (alert.alertType === "invalid_payload") {
    return "Invalid payload";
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

function getAlertActionButton(alert) {
  if (alert.status === "Resolved") {
    return `
      <button class="btn btn-sm btn-outline-secondary" disabled>
        Resolved
      </button>
    `;
  }

  return `
    <button
      class="btn btn-sm btn-primary resolve-alert-btn"
      data-id="${alert.id}"
    >
      Mark as Resolved
    </button>
  `;
}

function resolveAlert(alertId) {
  const alert = healthAlerts.find(function (item) {
    return String(item.id) === String(alertId);
  });

  if (alert) {
    alert.status = "Resolved";
  }

  renderAlertsPage();
}