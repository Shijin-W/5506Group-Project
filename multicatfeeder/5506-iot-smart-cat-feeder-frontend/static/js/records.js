$(document).ready(async function () {
  await loadBackendData();

  initialiseRecordsPage();

  $("#catFilter").on("change", function () {
    renderRecordsTable();
  });

  $("#dateFilter").on("change", async function () {
    const selectedDate = $("#dateFilter").val();

    if (selectedDate) {
      await loadBackendData(selectedDate);
      populateCatFilter();
    }

    renderRecordsTable();
  });

  $("#resetFiltersBtn").on("click", async function () {
    $("#catFilter").val("all");
    $("#dateFilter").val("");

    await loadBackendData();
    populateCatFilter();
    renderRecordsTable();
  });
});

function initialiseRecordsPage() {
  populateCatFilter();

  if (currentDataDate) {
    $("#dateFilter").val(currentDataDate);
  }

  renderRecordsTable();
}

function populateCatFilter() {
  const catFilter = $("#catFilter");
  const selectedValue = catFilter.val() || "all";

  catFilter.empty();
  catFilter.append(`<option value="all">All Cats</option>`);

  cats.forEach(function (cat) {
    const option = `
      <option value="${cat.id}">
        ${cat.name}
      </option>
    `;

    catFilter.append(option);
  });

  catFilter.val(selectedValue);
}

function renderRecordsTable() {
  const tableBody = $("#recordsTable");
  tableBody.empty();

  const filteredRecords = getFilteredRecords();

  updateSummaryCards(filteredRecords);

  if (filteredRecords.length === 0) {
    tableBody.html(`
      <tr>
        <td colspan="7" class="text-center text-muted">
          No feeding records found for the selected date.
        </td>
      </tr>
    `);

    return;
  }

  filteredRecords.forEach(function (record) {
    const cat = cats.find(function (item) {
      return item.id === record.catId;
    });

    const rfidTag = record.rfidTag || (cat ? cat.rfidTag : "Unknown");
    const duration = getDurationLabel(record);

    const row = `
      <tr>
        <td>${record.id}</td>
        <td>
          <strong>🐱 ${record.catName}</strong>
        </td>
        <td>${rfidTag}</td>
        <td>${record.startTime || "-"}</td>
        <td>${record.endTime || "-"}</td>
        <td>${duration}</td>
        <td><strong>${record.intakeGrams}g</strong></td>
      </tr>
    `;

    tableBody.append(row);
  });
}

function getFilteredRecords() {
  const selectedCatId = $("#catFilter").val();
  const selectedDate = $("#dateFilter").val();

  let filteredRecords = feedingRecords;

  if (selectedCatId !== "all") {
    filteredRecords = filteredRecords.filter(function (record) {
      return record.catId === Number(selectedCatId);
    });
  }

  if (selectedDate !== "") {
    filteredRecords = filteredRecords.filter(function (record) {
      return record.startTime.startsWith(selectedDate);
    });
  }

  return filteredRecords;
}

function updateSummaryCards(records) {
  const totalRecords = records.length;

  const totalIntake = records.reduce(function (sum, record) {
    return sum + Number(record.intakeGrams);
  }, 0);

  const averageIntake =
    totalRecords === 0 ? 0 : Math.round(totalIntake / totalRecords);

  $("#totalRecords").text(totalRecords);
  $("#recordsTotalIntake").text(roundOneDecimal(totalIntake) + "g");
  $("#averageIntake").text(averageIntake + "g");
}

function getDurationLabel(record) {
  if (record.durationSec && record.durationSec > 0) {
    return Math.round(record.durationSec) + " sec";
  }

  return calculateDuration(record.startTime, record.endTime);
}

function calculateDuration(startTime, endTime) {
  const start = new Date(startTime);
  const end = new Date(endTime);

  if (isNaN(start.getTime()) || isNaN(end.getTime())) {
    return "-";
  }

  const differenceMs = end - start;
  const differenceMinutes = Math.round(differenceMs / 1000 / 60);

  return differenceMinutes + " min";
}