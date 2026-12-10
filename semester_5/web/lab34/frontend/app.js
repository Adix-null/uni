const API_URL = "/api/train";

const trainList = document.querySelector("#train-list");
const trainCount = document.querySelector("#train-count");
const emptyState = document.querySelector("#empty-state");
const loadingIndicator = document.querySelector("#loading");
const main = document.querySelector("main");
const notice = document.querySelector("#notice");
const searchForm = document.querySelector("#search-form");
const searchInput = document.querySelector("#search-id");
const showAllButton = document.querySelector("#show-all");
const trainForm = document.querySelector("#train-form");
const trainJson = document.querySelector("#train-json");
const editorHeading = document.querySelector("#editor-heading");
const saveButton = document.querySelector("#save-train");
const cancelEditButton = document.querySelector("#cancel-edit");

const blankTrain = {
  traukinys: {
    id: "LG24-A15",
    ratai: {
      gamintojas: "Wheel manufacturer",
      "medžiaga": "ER6",
      tarpas_mm: 1500,
      diametras_cm: 94.5
    },
    vagonas: [
      {
        id: "LT-7305",
        pagaminimo_data: "2018-02-24",
        nutraukimo_data: "2045-01-01",
        tipas: "lokomotyvas",
        svoris_t: 57,
        galia_MW: 6
      }
    ]
  }
};

let editingId = null;
let trains = [];
let activeRequests = 0;

function showNotice(message, isError = false) {
  notice.textContent = message;
  notice.classList.toggle("error", isError);
  notice.hidden = !message;
}

async function request(path = "", options = {}) {
  const headers = new Headers(options.headers);
  headers.set("Accept", "application/json");
  if (options.body) {
    headers.set("Content-Type", "application/json");
  }

  activeRequests += 1;
  loadingIndicator.hidden = false;
  main.setAttribute("aria-busy", "true");

  try {
    const response = await fetch(`${API_URL}${path}`, { ...options, headers });
    if (response.status === 204) {
      return null;
    }

    const body = await response.json();
    if (!response.ok) {
      const details = Array.isArray(body.details)
        ? body.details.map(({ path: errorPath, message: errorMessage }) => `${errorPath}: ${errorMessage}`).join("\n")
        : "";
      throw new Error([body.error || "Request failed", details].filter(Boolean).join("\n"));
    }
    return body;
  } finally {
    activeRequests -= 1;
    loadingIndicator.hidden = activeRequests === 0;
    main.setAttribute("aria-busy", String(activeRequests > 0));
  }
}

function renderTrains() {
  trainList.replaceChildren();
  trainCount.textContent = `${trains.length} train${trains.length === 1 ? "" : "s"}`;
  emptyState.hidden = trains.length > 0;

  for (const train of trains) {
    const data = train.traukinys;
    const row = document.createElement("tr");
    const idCell = document.createElement("th");
    idCell.scope = "row";
    idCell.textContent = data.id;
    row.append(idCell);

    const manufacturerCell = document.createElement("td");
    manufacturerCell.dataset.label = "Wheel manufacturer";
    manufacturerCell.textContent = data.ratai.gamintojas;
    row.append(manufacturerCell);

    const wagonCell = document.createElement("td");
    wagonCell.dataset.label = "Wagons";
    wagonCell.textContent = String(data.vagonas.length);
    row.append(wagonCell);

    const actionsCell = document.createElement("td");
    actionsCell.dataset.label = "Actions";
    const actions = document.createElement("div");
    actions.className = "row-actions";

    const editButton = document.createElement("button");
    editButton.type = "button";
    editButton.className = "button-secondary";
    editButton.textContent = "Edit";
    editButton.addEventListener("click", () => beginEdit(train));
    actions.append(editButton);

    const deleteButton = document.createElement("button");
    deleteButton.type = "button";
    deleteButton.className = "delete-button";
    deleteButton.textContent = "Delete";
    deleteButton.addEventListener("click", () => deleteTrain(data.id));
    actions.append(deleteButton);

    actionsCell.append(actions);
    row.append(actionsCell);
    trainList.append(row);
  }
}

async function loadTrains() {
  trains = await request();
  renderTrains();
}

function beginEdit(train) {
  editingId = train.traukinys.id;
  trainJson.value = JSON.stringify(train, null, 2);
  editorHeading.textContent = `Edit train ${editingId}`;
  saveButton.textContent = "Save changes";
  cancelEditButton.hidden = false;
  document.querySelector("#editor").scrollIntoView({ behavior: "smooth" });
  trainJson.focus();
}

function resetEditor() {
  editingId = null;
  trainJson.value = JSON.stringify(blankTrain, null, 2);
  editorHeading.textContent = "Create a train";
  saveButton.textContent = "Create train";
  cancelEditButton.hidden = true;
}

async function deleteTrain(id) {
  if (!window.confirm(`Delete train ${id}? This cannot be undone.`)) {
    return;
  }

  try {
    await request(`/${encodeURIComponent(id)}`, { method: "DELETE" });
    if (editingId === id) {
      resetEditor();
    }
    await loadTrains();
    showNotice(`Train ${id} deleted.`);
  } catch (error) {
    showNotice(error.message, true);
  }
}

searchForm.addEventListener("submit", async (event) => {
  event.preventDefault();
  const id = searchInput.value.trim();
  if (!id) {
    return;
  }

  try {
    trains = [await request(`/${encodeURIComponent(id)}`)];
    renderTrains();
    showNotice(`Showing train ${id}.`);
  } catch (error) {
    showNotice(error.message, true);
  }
});

showAllButton.addEventListener("click", async () => {
  searchInput.value = "";
  try {
    await loadTrains();
    showNotice("");
  } catch (error) {
    showNotice(error.message, true);
  }
});

trainForm.addEventListener("submit", async (event) => {
  event.preventDefault();
  let train;
  try {
    train = JSON.parse(trainJson.value);
  } catch {
    showNotice("Train data must be valid JSON.", true);
    return;
  }

  try {
    const wasEditing = editingId !== null;
    const path = wasEditing ? `/${encodeURIComponent(editingId)}` : "";
    await request(path, {
      method: wasEditing ? "PUT" : "POST",
      body: JSON.stringify(train)
    });
    resetEditor();
    searchInput.value = "";
    await loadTrains();
    showNotice(wasEditing ? "Train updated." : "Train created.");
  } catch (error) {
    showNotice(error.message, true);
  }
});

cancelEditButton.addEventListener("click", resetEditor);

resetEditor();
loadTrains().catch((error) => showNotice(error.message, true));
