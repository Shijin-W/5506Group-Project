$(document).ready(async function () {
  await loadBackendData();
  renderAnalyticsPage();
});

const chartColors = {
  cat1: {
    border: "rgba(37, 99, 235, 1)",
    background: "rgba(37, 99, 235, 0.65)"
  },
  cat2: {
    border: "rgba(22, 163, 74, 1)",
    background: "rgba(22, 163, 74, 0.65)"
  }
};

function renderAnalyticsPage() {
  const intakeByCat = calculateIntakeByCat();
  const frequencyByCat = calculateFrequencyByCat();

  renderAnalyticsSummary(intakeByCat);
  renderIntakeByCatChart(intakeByCat);
  renderFeedingFrequencyChart(frequencyByCat);
  renderIntakeTrendChart();
}

function calculateIntakeByCat() {
  const result = {};

  cats.forEach(function (cat) {
    result[cat.name] = Number(cat.todayIntakeGrams || 0);
  });

  return result;
}

function calculateFrequencyByCat() {
  const result = {};

  cats.forEach(function (cat) {
    result[cat.name] = 0;
  });

  feedingRecords.forEach(function (record) {
    if (result[record.catName] !== undefined) {
      result[record.catName] += 1;
    }
  });

  return result;
}

function renderAnalyticsSummary(intakeByCat) {
  const catNames = Object.keys(intakeByCat);

  let highestCat = "-";
  let lowestCat = "-";
  let highestValue = -1;
  let lowestValue = Infinity;

  catNames.forEach(function (catName) {
    const intake = Number(intakeByCat[catName]);

    if (intake > highestValue) {
      highestValue = intake;
      highestCat = catName + " (" + roundOneDecimal(intake) + "g)";
    }

    if (intake < lowestValue) {
      lowestValue = intake;
      lowestCat = catName + " (" + roundOneDecimal(intake) + "g)";
    }
  });

  const totalIntake = feedingRecords.reduce(function (sum, record) {
    return sum + Number(record.intakeGrams);
  }, 0);

  const averageIntake =
    feedingRecords.length === 0
      ? 0
      : Math.round(totalIntake / feedingRecords.length);

  $("#highestIntakeCat").text(highestCat);
  $("#lowestIntakeCat").text(lowestCat);
  $("#analyticsAverageIntake").text(averageIntake + "g");
}

function renderIntakeByCatChart(intakeByCat) {
  const labels = Object.keys(intakeByCat);
  const values = Object.values(intakeByCat);

  const colors = labels.map(function (_label, index) {
    return index === 0 ? chartColors.cat1.background : chartColors.cat2.background;
  });

  const borders = labels.map(function (_label, index) {
    return index === 0 ? chartColors.cat1.border : chartColors.cat2.border;
  });

  const ctx = document.getElementById("intakeByCatChart");

  new Chart(ctx, {
    type: "bar",
    data: {
      labels: labels,
      datasets: [
        {
          label: "Total Intake Today (g)",
          data: values,
          backgroundColor: colors,
          borderColor: borders,
          borderWidth: 1,
          borderRadius: 8
        }
      ]
    },
    options: {
      responsive: true,
      plugins: {
        legend: {
          display: true
        }
      },
      scales: {
        y: {
          beginAtZero: true,
          grid: {
            color: "rgba(148, 163, 184, 0.22)"
          },
          title: {
            display: true,
            text: "Food Intake (g)"
          }
        },
        x: {
          grid: {
            display: false
          }
        }
      }
    }
  });
}

function renderFeedingFrequencyChart(frequencyByCat) {
  const labels = Object.keys(frequencyByCat);
  const values = Object.values(frequencyByCat);

  const colors = labels.map(function (_label, index) {
    return index === 0 ? chartColors.cat1.background : chartColors.cat2.background;
  });

  const borders = labels.map(function (_label, index) {
    return index === 0 ? chartColors.cat1.border : chartColors.cat2.border;
  });

  const ctx = document.getElementById("feedingFrequencyChart");

  new Chart(ctx, {
    type: "bar",
    data: {
      labels: labels,
      datasets: [
        {
          label: "Feeding Count",
          data: values,
          backgroundColor: colors,
          borderColor: borders,
          borderWidth: 1,
          borderRadius: 8
        }
      ]
    },
    options: {
      responsive: true,
      plugins: {
        legend: {
          display: true
        }
      },
      scales: {
        y: {
          beginAtZero: true,
          ticks: {
            stepSize: 1
          },
          grid: {
            color: "rgba(148, 163, 184, 0.22)"
          },
          title: {
            display: true,
            text: "Number of Feedings"
          }
        },
        x: {
          grid: {
            display: false
          }
        }
      }
    }
  });
}

function renderIntakeTrendChart() {
  const labels = feedingRecords.map(function (record) {
    return record.catName + " " + (record.startTime || "").substring(11);
  });

  const values = feedingRecords.map(function (record) {
    return Number(record.intakeGrams);
  });

  const pointColors = feedingRecords.map(function (record) {
    return record.catId === 1 ? chartColors.cat1.border : chartColors.cat2.border;
  });

  const ctx = document.getElementById("intakeTrendChart");

  new Chart(ctx, {
    type: "line",
    data: {
      labels: labels,
      datasets: [
        {
          label: "Intake per Feeding (g)",
          data: values,
          fill: false,
          tension: 0.25,
          borderColor: chartColors.cat1.border,
          backgroundColor: chartColors.cat1.background,
          pointBackgroundColor: pointColors,
          pointBorderColor: pointColors,
          pointRadius: 5,
          pointHoverRadius: 7
        }
      ]
    },
    options: {
      responsive: true,
      plugins: {
        legend: {
          display: true
        }
      },
      scales: {
        y: {
          beginAtZero: true,
          grid: {
            color: "rgba(148, 163, 184, 0.22)"
          },
          title: {
            display: true,
            text: "Food Intake (g)"
          }
        },
        x: {
          grid: {
            color: "rgba(148, 163, 184, 0.12)"
          }
        }
      }
    }
  });
}