const DEPT_POSITIONS = [
    { x: 300, y: 70 },    // 0 General Medicine
    { x: 110, y: 190 },   // 1 Cardiology
    { x: 490, y: 190 },   // 2 Neurology
    { x: 110, y: 310 },   // 3 Orthopedics
    { x: 300, y: 190 },   // 4 Emergency (hub)
    { x: 490, y: 310 }    // 5 Pediatrics
];

const VIEWS = {
    dashboard: ["Dashboard", "Live overview of the hospital"],
    register: ["Register Patient", "AI triage suggests a department and priority"],
    queues: ["Waiting Lines", "Normal queue (FIFO) and urgent heap (min-heap)"],
    patients: ["Patient Records", "Hash table records with a BST index"],
    doctors: ["Doctors", "Linked list of doctors and their workload"],
    network: ["Referral Network", "Department graph with BFS, DFS and nearest search"],
    structures: ["Data Structures", "How each structure is used in MediAssist"],
    advanced: ["Appointments and Records", "Book visits, search records, see history and statistics"]
};

const SAMPLES = [
    { name: "Ali Raza", age: 45, symptoms: "severe chest pain and shortness of breath" },
    { name: "Sara Khan", age: 8, symptoms: "fever and cough for three days" },
    { name: "Hina Malik", age: 70, symptoms: "moderate knee pain" },
    { name: "Bilal Ahmed", age: 30, symptoms: "headache and tingling in hands" },
    { name: "Omar Farooq", age: 25, symptoms: "cold and mild cough" }
];
let sampleIndex = 0;

const state = {
    departments: [],
    links: {},
    doctors: [],
    patients: [],
    queue: [],
    heap: [],
    bst: [],
    stats: {},
    highlight: []
};

// Appointment, history and statistics data from /api/extras
const extras = {
    appointments: [],
    history: [],
    stats: null
};

// Remembers the last dropdown contents, so they are only rebuilt when something changes
let lastPatientOptions = "";
let lastDoctorOptions = "";

function $(id) {
    return document.getElementById(id);
}

function esc(text) {
    const box = document.createElement("div");
    box.textContent = text ?? "";
    return box.innerHTML;
}

let toastTimer = null;

function toast(message, ok) {
    const box = $("toast");
    box.textContent = message;
    box.className = ok ? "show ok" : "show err";
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => { box.className = ""; }, 3000);
}

// Sends a request to the C++ server and splits the reply into status and data lines
async function call(method, url, fields) {
    const options = { method: method };
    let target = url;

    if (fields) {
        const body = new URLSearchParams(fields).toString();
        if (method === "GET") {
            target = url + "?" + body;
        }
        else {
            options.body = body;
            options.headers = { "Content-Type": "application/x-www-form-urlencoded" };
        }
    }

    const response = await fetch(target, options);
    const text = await response.text();
    const lines = text.split("\n");
    const head = lines[0].split("|");

    return {
        ok: head[0] === "OK",
        message: head.slice(1).join("|"),
        body: lines.slice(1).join("\n")
    };
}

function parseState(body) {
    const s = { departments: [], links: {}, doctors: [], patients: [], queue: [], heap: [], bst: [], stats: {} };

    body.split("\n").forEach((line) => {
        const f = line.split("|");
        if (f[0] === "DEPT") {
            s.departments.push({ id: +f[1], name: f[2], doctors: +f[3] });
        }
        else if (f[0] === "LINK") {
            s.links[+f[1]] = f[2] ? f[2].split(",").map(Number) : [];
        }
        else if (f[0] === "DOC") {
            s.doctors.push({ id: +f[1], name: f[2], specialty: f[3], deptId: +f[4], dept: f[5], available: f[6] === "1", load: +f[7] });
        }
        else if (f[0] === "PAT") {
            s.patients.push({ id: +f[1], name: f[2], age: f[3], symptoms: f[4], deptId: +f[5], dept: f[6], doctorId: +f[7], doctor: f[8], priority: +f[9], status: f[10], reason: f[11] || "" });
        }
        else if (f[0] === "QUEUE") {
            s.queue.push({ id: f[1], name: f[2] });
        }
        else if (f[0] === "HEAP") {
            s.heap.push({ id: +f[1], priority: +f[2], order: +f[3], name: f[4] });
        }
        else if (f[0] === "BST") {
            s.bst = (f[1] || "").split(" ").filter(Boolean);
        }
        else if (f[0] === "STAT") {
            s.stats = { total: +f[1], queue: +f[2], heap: +f[3], free: +f[4] };
        }
    });
    return s;
}

async function refresh() {
    const r = await call("GET", "/api/state");
    Object.assign(state, parseState(r.body));
    render();
}

async function act(url, fields) {
    const r = await call("POST", url, fields);
    toast(r.message, r.ok);
    await refresh();
    return r;
}

// ---------- Navigation ----------

function showView(name) {
    if (!VIEWS[name]) {
        name = "dashboard";
    }
    document.querySelectorAll(".view").forEach((v) => v.classList.toggle("active", v.id === "view-" + name));
    document.querySelectorAll(".nav a").forEach((a) => a.classList.toggle("active", a.dataset.view === name));
    $("pageTitle").textContent = VIEWS[name][0];
    $("pageSub").textContent = VIEWS[name][1];
    history.replaceState(null, "", "#" + name);
    if (name === "network") {
        renderNetwork();
    }
}

// ---------- Rendering ----------

function render() {
    const st = state.stats;

    $("stats").innerHTML = [
        ["Patients on record", st.total ?? 0],
        ["Normal queue", st.queue ?? 0],
        ["Urgent heap", st.heap ?? 0],
        ["Free doctors", st.free ?? 0]
    ].map(([label, value]) => `<div class="stat"><b>${value}</b><span>${label}</span></div>`).join("");

    renderDsMap();
    renderDonut();
    renderRecent();
    renderQueues();
    renderPatients();
    renderDoctors();
    renderDepartmentSelects();
    renderNetwork();

    $("bst").innerHTML = state.bst.length
        ? state.bst.map((id) => `<span class="chip">${esc(id)}</span>`).join("")
        : '<p class="muted">The tree is empty.</p>';

    renderStructures();
}

function renderDsMap() {
    const rows = [
        ["LL", "Linked list", "Doctor roster and workload", state.doctors.length + " doctors"],
        ["Q", "Queue", "Normal patients, first come first served", state.queue.length + " waiting"],
        ["H", "Min-heap", "Urgent patients by priority, then arrival", state.heap.length + " urgent"],
        ["HT", "Hash table", "Patient records looked up by ID", state.patients.length + " records"],
        ["BST", "Binary search tree", "Patient IDs in sorted order", state.bst.length + " indexed"],
        ["G", "Graph", "Department referral network", state.departments.length + " departments"]
    ];

    $("dsMap").innerHTML = rows.map(([badge, name, desc, count]) => `
        <div class="ds-row">
            <span class="badge">${badge}</span>
            <div><b>${name}</b><small>${desc}</small></div>
            <span class="ds-count">${count}</span>
        </div>`).join("");
}

function renderDonut() {
    const active = state.patients.filter((p) => p.status !== "Discharged");
    const counts = [1, 2, 3, 4].map((level) => active.filter((p) => p.priority === level).length);
    const total = counts.reduce((a, b) => a + b, 0);
    const colors = ["#e11d48", "#f97316", "#f59e0b", "#10b981"];
    const labels = ["P1 Critical", "P2 Urgent", "P3 Semi-urgent", "P4 Routine"];
    const circumference = 2 * Math.PI * 70;

    let arcs = "";
    if (total === 0) {
        arcs = '<circle cx="100" cy="100" r="70" class="donut-empty"></circle>';
    }
    else {
        let offset = 0;
        counts.forEach((count, i) => {
            if (count === 0) {
                return;
            }
            const length = (count / total) * circumference;
            arcs += `<circle cx="100" cy="100" r="70" fill="none" stroke="${colors[i]}" stroke-width="28"
                        stroke-dasharray="${length} ${circumference}" stroke-dashoffset="${-offset}"></circle>`;
            offset += length;
        });
    }

    $("donut").innerHTML = `
        <g transform="rotate(-90 100 100)">${arcs}</g>
        <text x="100" y="98" text-anchor="middle" class="donut-num">${total}</text>
        <text x="100" y="118" text-anchor="middle" class="donut-lbl">active</text>`;

    $("legend").innerHTML = labels.map((label, i) =>
        `<div class="leg"><i style="background:${colors[i]}"></i>${label}<b>${counts[i]}</b></div>`).join("");
}

function renderRecent() {
    const recent = [...state.patients].sort((a, b) => b.id - a.id).slice(0, 5);
    $("recent").innerHTML = recent.length
        ? recent.map((p) => `
            <div class="line">
                <span class="pri p${p.priority}">P${p.priority}</span>
                <div><b>${esc(p.name)}</b><small>${esc(p.dept)} · ${esc(p.status)}</small></div>
                <span class="muted">#${p.id}</span>
            </div>`).join("")
        : '<p class="muted">No admissions yet. Register a patient to begin.</p>';
}

function renderQueues() {
    $("queue").innerHTML = state.queue.length
        ? state.queue.map((q, i) => `<div class="line"><span class="muted">${i + 1}.</span><div>#${esc(q.id)} ${esc(q.name)}</div></div>`).join("")
        : '<p class="muted">No patients waiting.</p>';

    const heap = [...state.heap].sort((a, b) => a.priority - b.priority || a.order - b.order);
    $("heap").innerHTML = heap.length
        ? heap.map((h) => `<div class="line"><span class="pri p${h.priority}">P${h.priority}</span><div>#${h.id} ${esc(h.name)}</div></div>`).join("")
        : '<p class="muted">No urgent patients waiting.</p>';
}

function renderPatients() {
    const filter = $("search").value.trim().toLowerCase();
    const rows = state.patients.filter((p) =>
        !filter || String(p.id).includes(filter) || p.name.toLowerCase().includes(filter));

    if (!rows.length) {
        $("patients").innerHTML = '<p class="muted">No patients found.</p>';
        return;
    }

    $("patients").innerHTML = `
        <table>
            <tr><th>ID</th><th>Patient</th><th>Department</th><th>Doctor</th><th>Priority</th><th>Status</th><th></th></tr>
            ${rows.map((p) => `
                <tr data-open="${p.id}">
                    <td>#${p.id}</td>
                    <td><b>${esc(p.name)}</b> (${esc(p.age)})<small>${esc(p.symptoms)}</small></td>
                    <td>${esc(p.dept)}</td>
                    <td>${esc(p.doctor)}</td>
                    <td><span class="pri p${p.priority}">P${p.priority}</span></td>
                    <td>${esc(p.status)}</td>
                    <td>
                        ${p.status === "Discharged" ? "" : `<button class="btn small primary" data-action="discharge" data-id="${p.id}">Discharge</button>`}
                        <button class="btn small danger" data-action="cancel" data-id="${p.id}">Cancel</button>
                    </td>
                </tr>`).join("")}
        </table>`;
}

function initials(name) {
    return name.replace("Dr. ", "").split(" ").map((w) => w[0]).join("").slice(0, 2);
}

function renderDoctors() {
    $("doctors").innerHTML = state.doctors.map((d) => `
        <div class="doctor-card">
            <div class="avatar">${esc(initials(d.name))}</div>
            <div>
                <b>${esc(d.name)}</b>
                <small>${esc(d.specialty)} · ${esc(d.dept)}</small><br>
                <small>${d.load} active patient(s)</small>
            </div>
            <button class="btn small ${d.available ? "primary" : "off"}" data-action="toggle" data-id="${d.id}">
                ${d.available ? "Available" : "Unavailable"}
            </button>
        </div>`).join("");
}

function renderDepartmentSelects() {
    const current = $("deptSelect").value;
    $("deptSelect").innerHTML = state.departments.map((d) =>
        `<option value="${d.id}">${esc(d.name)} (${d.doctors} doctor${d.doctors === 1 ? "" : "s"})</option>`).join("");
    if (current) {
        $("deptSelect").value = current;
    }
    $("doctorDept").innerHTML = state.departments.map((d) =>
        `<option value="${d.id}">${esc(d.name)}</option>`).join("");
}

function renderNetwork() {
    if (!state.departments.length) {
        return;
    }

    const hot = state.highlight;
    const drawn = {};
    let edges = "";
    let nodes = "";

    state.departments.forEach((d) => {
        (state.links[d.id] || []).forEach((other) => {
            const key = Math.min(d.id, other) + "-" + Math.max(d.id, other);
            if (drawn[key]) {
                return;
            }
            drawn[key] = true;
            const a = DEPT_POSITIONS[d.id];
            const b = DEPT_POSITIONS[other];
            const isHot = hot.includes(d.id) && hot.includes(other);
            edges += `<line class="edge ${isHot ? "hot" : ""}" x1="${a.x}" y1="${a.y}" x2="${b.x}" y2="${b.y}"></line>`;
        });
    });

    state.departments.forEach((d) => {
        const p = DEPT_POSITIONS[d.id];
        const cls = hot.includes(d.id) ? "hot" : (d.doctors > 0 ? "" : "idle");
        nodes += `
            <g>
                <circle class="node ${cls}" cx="${p.x}" cy="${p.y}" r="36"></circle>
                <text class="count" x="${p.x}" y="${p.y + 6}" text-anchor="middle">${d.doctors}</text>
                <text class="label" x="${p.x}" y="${p.y + 58}" text-anchor="middle">${esc(d.name)}</text>
            </g>`;
    });

    $("graphSvg").innerHTML = edges + nodes;
}

function renderStructures() {
    const items = [
        ["Linked list", "Doctor roster with least-loaded lookup", state.doctors.length + " doctors"],
        ["Queue", "Normal patients, first come first served", state.queue.length + " waiting"],
        ["Min-heap", "Urgent patients ordered by priority, then arrival", state.heap.length + " urgent"],
        ["Hash table", "Patient records with fast lookup by ID", state.patients.length + " records"],
        ["BST", "Patient IDs kept in sorted order for search", state.bst.length + " indexed"],
        ["Graph", "Referral network with BFS, DFS and nearest search", state.departments.length + " departments"],
        ["Appointment list", "Bookings in a linked list, checked for double-booking", extras.appointments.length + " bookings"],
        ["Name hash table", "Patients found by exact name, using chaining", state.patients.length + " indexed"],
        ["Treatment history", "Discharged visits in a linked list, newest first", extras.history.length + " visits"]
    ];

    $("structureGrid").innerHTML = items.map(([name, desc, count]) => `
        <div class="ds-card">
            <span class="ds-count-big">${count}</span>
            <h4>${name}</h4>
            <p>${desc}</p>
        </div>`).join("");
}

function openPatient(id) {
    const p = state.patients.find((x) => x.id === +id);
    if (!p) {
        return;
    }
    const reasons = p.reason ? p.reason.split("~") : [];

    $("dialogBody").innerHTML = `
        <h3>${esc(p.name)} <span class="muted">#${p.id}</span></h3>
        <div class="detail-grid">
            <div><span>Age</span><b>${esc(p.age)}</b></div>
            <div><span>Department</span><b>${esc(p.dept)}</b></div>
            <div><span>Doctor</span><b>${esc(p.doctor)}</b></div>
            <div><span>Priority</span><b><span class="pri p${p.priority}">P${p.priority}</span></b></div>
            <div><span>Status</span><b>${esc(p.status)}</b></div>
        </div>
        <p><b>Symptoms:</b> ${esc(p.symptoms)}</p>
        <h4>Why the AI decided this</h4>
        <ul>${reasons.map((r) => `<li>${esc(r)}</li>`).join("")}</ul>`;

    $("patientDialog").showModal();
}

// ---------- Appointments and Records ----------

async function loadExtras() {
    const r = await call("GET", "/api/extras");
    if (!r.ok) {
        return;
    }

    const loaded = { appointments: [], history: [], stats: null };
    r.body.split("\n").forEach((line) => {
        const f = line.split("|");
        if (f[0] === "APPT") {
            loaded.appointments.push({ id: f[1], patient: f[2], doctor: f[4], date: f[6], slot: f[7], status: f[8] });
        }
        else if (f[0] === "HIST") {
            loaded.history.push({ patientId: f[1], name: f[2], dept: f[3], priority: f[4], time: f[5] });
        }
        else if (f[0] === "STATS") {
            loaded.stats = { depts: f[1].split(",").map(Number), prios: f[2].split(",").map(Number) };
        }
    });

    extras.appointments = loaded.appointments;
    extras.history = loaded.history;
    extras.stats = loaded.stats;
    renderExtras();
}

function renderExtras() {
    // Booking dropdowns: only rebuilt when the list of patients or doctors has changed
    const patientOptions = state.patients
        .filter((p) => p.status !== "Discharged")
        .map((p) => `<option value="${p.id}">#${p.id} ${esc(p.name)}</option>`).join("");
    const doctorOptions = state.doctors
        .map((d) => `<option value="${d.id}">${esc(d.name)} (${esc(d.dept)})</option>`).join("");

    if (patientOptions !== lastPatientOptions) {
        $("apptPatient").innerHTML = patientOptions;
        lastPatientOptions = patientOptions;
    }
    if (doctorOptions !== lastDoctorOptions) {
        $("apptDoctor").innerHTML = doctorOptions;
        lastDoctorOptions = doctorOptions;
    }

    $("appointments").innerHTML = extras.appointments.length
        ? extras.appointments.map((a) => `
            <div class="line">
                <div><b>#${esc(a.id)} ${esc(a.patient)}</b><small>${esc(a.doctor)} · ${esc(a.date)} at ${esc(a.slot)}</small></div>
                <span class="chip">${esc(a.status)}</span>
                ${a.status === "Booked" ? `<button class="btn small danger" data-action="cancel-appt" data-id="${a.id}">Cancel</button>` : ""}
            </div>`).join("")
        : '<p class="muted">No appointments yet.</p>';

    if (extras.stats) {
        const deptRows = state.departments.map((d, i) =>
            `<div class="leg"><i style="background:var(--indigo)"></i>${esc(d.name)}<b>${extras.stats.depts[i] ?? 0}</b></div>`).join("");
        const labels = ["P1 Critical", "P2 Urgent", "P3 Semi-urgent", "P4 Routine"];
        const prioRows = labels.map((label, i) =>
            `<div class="leg"><i style="background:var(--rose)"></i>${label}<b>${extras.stats.prios[i] ?? 0}</b></div>`).join("");
        $("statsBox").innerHTML = `<p class="sub">Active patients by department</p>${deptRows}
                                   <p class="sub" style="margin-top:14px">Active patients by priority</p>${prioRows}`;
    }

    $("historyList").innerHTML = extras.history.length
        ? extras.history.map((h) => `
            <div class="line">
                <span class="pri p${h.priority}">P${h.priority}</span>
                <div><b>${esc(h.name)}</b><small>${esc(h.dept)} · patient #${esc(h.patientId)}</small></div>
                <span class="muted">treatment ${esc(h.time)}</span>
            </div>`).join("")
        : '<p class="muted">No discharged patients yet.</p>';

    // The structures page also shows these counts
    renderStructures();
}

// ---------- Event handlers ----------

document.querySelectorAll(".nav a").forEach((link) => {
    link.addEventListener("click", (e) => {
        e.preventDefault();
        showView(link.dataset.view);
    });
});

$("search").addEventListener("input", renderPatients);

$("bstSearchBtn").addEventListener("click", async () => {
    const id = $("search").value.trim();
    if (!/^\d+$/.test(id)) {
        toast("Type a numeric patient ID to search the BST.", false);
        return;
    }
    const r = await call("GET", "/api/search", { id: id });
    const inTree = r.body.includes("INBST|1");
    toast(r.ok ? r.message + (inTree ? " Found in BST." : " Not in BST.") : r.message, r.ok);
});

$("fillSampleBtn").addEventListener("click", () => {
    const sample = SAMPLES[sampleIndex % SAMPLES.length];
    sampleIndex++;
    const fields = $("registerForm").elements;
    fields.namedItem("name").value = sample.name;
    fields.namedItem("age").value = sample.age;
    fields.namedItem("symptoms").value = sample.symptoms;
});

$("previewBtn").addEventListener("click", async () => {
    const form = new FormData($("registerForm"));
    const r = await call("POST", "/api/analyze", { symptoms: form.get("symptoms"), age: form.get("age") });
    if (!r.ok) {
        toast(r.message, false);
        return;
    }

    const line = r.body.split("\n").find((l) => l.startsWith("TRI|"));
    const f = line.split("|");
    const reasons = f[6] ? f[6].split("~") : [];
    const flagged = f[5] === "1";

    $("triage").innerHTML = `
        <div class="triage ${flagged ? "flag" : ""}">
            <div class="triage-head">
                <div><small>AI suggestion</small><b>${esc(f[2])}</b></div>
                <span class="pri p${f[3]}">P${f[3]}</span>
            </div>
            <div class="conf">Confidence ${f[4]}%
                <div class="bar"><i style="width:${f[4]}%"></i></div>
            </div>
            ${flagged ? '<p class="alert">Red-flag symptoms detected: treat as urgent</p>' : ""}
            <ul>${reasons.map((x) => `<li>${esc(x)}</li>`).join("")}</ul>
        </div>`;
});

$("registerForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const r = await call("POST", "/api/register", Object.fromEntries(new FormData(e.target)));
    $("registerMsg").textContent = r.message;
    $("registerMsg").className = "msg " + (r.ok ? "good" : "bad");
    if (r.ok) {
        e.target.reset();
    }
    await refresh();
    await loadExtras();
});

$("doctorForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    await act("/api/doctor", Object.fromEntries(new FormData(e.target)));
    e.target.reset();
});

$("exploreBtn").addEventListener("click", async () => {
    const r = await call("GET", "/api/referral", { from: $("deptSelect").value });
    if (!r.ok) {
        toast(r.message, false);
        return;
    }

    const rows = {};
    r.body.split("\n").forEach((line) => {
        const i = line.indexOf("|");
        if (i > 0) {
            rows[line.slice(0, i)] = line.slice(i + 1);
        }
    });

    const show = (path) => path ? path.split(">").map(esc).join(" → ") : "none available";

    // Highlight the nearest referral route on the network diagram
    const names = rows.NEAREST ? rows.NEAREST.split(">") : [];
    state.highlight = names
        .map((n) => state.departments.find((d) => d.name === n))
        .filter(Boolean)
        .map((d) => d.id);
    renderNetwork();

    $("explore").innerHTML = `
        <p><b>Breadth-first (BFS):</b> ${show(rows.BFS)}</p>
        <p><b>Depth-first (DFS):</b> ${show(rows.DFS)}</p>
        <p><b>Nearest department with a free doctor:</b> ${show(rows.NEAREST)}</p>`;
});

$("apptForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const r = await call("POST", "/api/appt/book", Object.fromEntries(new FormData(e.target)));
    toast(r.message, r.ok);
    if (r.ok) {
        e.target.reset();
    }
    await loadExtras();
});

$("nameForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const name = new FormData(e.target).get("name");
    const r = await call("GET", "/api/findname", { name: name });

    const hits = r.body.split("\n").filter((l) => l.startsWith("HIT|")).map((l) => l.split("|"));
    $("nameResult").innerHTML = hits.length
        ? hits.map((f) => `<div class="line"><div><b>#${esc(f[1])} ${esc(f[2])}</b><small>${esc(f[3])}</small></div></div>`).join("")
        : `<p class="muted">${esc(r.message)}</p>`;
});

$("rangeForm").addEventListener("submit", async (e) => {
    e.preventDefault();
    const f = new FormData(e.target);
    const r = await call("GET", "/api/range", { from: f.get("from"), to: f.get("to") });
    if (!r.ok) {
        toast(r.message, false);
        return;
    }

    const line = r.body.split("\n").find((l) => l.startsWith("RANGE|")) || "RANGE|";
    const ids = line.slice(6).trim().split(" ").filter(Boolean);
    $("rangeResult").innerHTML = ids.length
        ? ids.map((id) => `<span class="chip">#${esc(id)}</span>`).join("")
        : '<p class="muted">No patients in this range.</p>';
});

$("closeDialog").addEventListener("click", () => $("patientDialog").close());

document.addEventListener("click", async (e) => {
    const button = e.target.closest("button");

    if (!button) {
        const row = e.target.closest("tr[data-open]");
        if (row) {
            openPatient(row.dataset.open);
        }
        return;
    }

    const action = button.dataset.action;
    const id = button.dataset.id;

    if (action === "treat") {
        await act("/api/process", { type: button.dataset.type });
        await loadExtras();
    }
    else if (action === "discharge") {
        await act("/api/discharge", { id: id });
        await loadExtras();
    }
    else if (action === "cancel") {
        if (confirm("Cancel this patient?")) {
            await act("/api/cancel", { id: id });
            await loadExtras();
        }
    }
    else if (action === "toggle") {
        await act("/api/doctor/toggle", { id: id });
    }
    else if (action === "cancel-appt") {
        if (confirm("Cancel this appointment?")) {
            const r = await call("POST", "/api/appt/cancel", { id: id });
            toast(r.message, r.ok);
            await loadExtras();
        }
    }
});

// ---------- Start ----------

showView(location.hash.slice(1) || "dashboard");
refresh();
loadExtras();
setInterval(refresh, 5000);
setInterval(loadExtras, 5000);