/* DataForge Studio — Client-Side CSV Analytics, Query Engine & Free Voice Agent */

const SAMPLE_CSVS = {
  stocks: `Symbol,Sector,Open,Close,Volume,ChangePct,Risk
AAPL,Technology,188.4,192.8,54200000,2.34,Low
NVDA,Semiconductors,118.2,126.5,89100000,7.02,High
MSFT,Technology,415.0,421.3,23400000,1.52,Low
TSLA,Automotive,242.5,235.1,71800000,-3.05,High
AMZN,E-Commerce,182.0,186.4,39500000,2.42,Medium
META,Social Media,495.2,508.7,18900000,2.73,Medium
GOOGL,Technology,174.1,176.9,21500000,1.61,Low
AMD,Semiconductors,155.8,162.4,48700000,4.24,High
JPM,Finance,198.0,201.2,11200000,1.62,Low
NFLX,Entertainment,648.0,661.5,5400000,2.08,Medium
INTC,Semiconductors,31.2,29.8,41200000,-4.49,High
V,Finance,276.5,279.1,6800000,0.94,Low`,
  aqi: `Date,Station,AQI,PM25,PM10,TempC,Humidity,Status
2026-12-01,Gulberg,182,114,195,18.5,62,Unhealthy
2026-12-01,DHA Phase 5,148,84,152,19.1,58,Moderate
2026-12-01,Model Town,210,142,230,18.0,65,Very Unhealthy
2026-12-02,Gulberg,195,126,210,17.4,67,Unhealthy
2026-12-02,DHA Phase 5,162,96,170,17.9,61,Unhealthy
2026-12-02,Johar Town,245,168,265,17.2,70,Very Unhealthy
2026-12-03,Cantt,135,72,140,20.2,54,Moderate
2026-12-03,Shahdara,312,228,340,16.8,74,Hazardous
2026-12-03,Model Town,224,151,242,17.5,66,Very Unhealthy
2026-12-04,Gulberg,168,101,180,19.4,59,Unhealthy
2026-12-04,DHA Phase 5,122,64,128,20.5,52,Moderate
2026-12-04,Shahdara,289,205,315,17.0,72,Very Unhealthy`
};

const state = {
  datasetName: 'stocks_sample.csv',
  headers: [],
  rows: [],
  history: [],
  profiles: [],
  explorer: {
    search: '',
    sortCol: null,
    sortDir: 'asc',
    page: 1,
    pageSize: 15
  },
  charts: {
    overview: null,
    studio: null,
    predict: null
  },
  recognition: null,
  isListening: false
};

/* ---------- CSV PARSER ---------- */
function parseCSV(text) {
  const lines = [];
  let row = [];
  let field = '';
  let inQuotes = false;

  for (let i = 0; i < text.length; i++) {
    const ch = text[i];
    const next = text[i + 1];

    if (inQuotes) {
      if (ch === '"' && next === '"') {
        field += '"';
        i++;
      } else if (ch === '"') {
        inQuotes = false;
      } else {
        field += ch;
      }
    } else {
      if (ch === '"') {
        inQuotes = true;
      } else if (ch === ',') {
        row.push(field.trim());
        field = '';
      } else if (ch === '\r' && next === '\n') {
        row.push(field.trim());
        lines.push(row);
        row = [];
        field = '';
        i++;
      } else if (ch === '\n' || ch === '\r') {
        row.push(field.trim());
        lines.push(row);
        row = [];
        field = '';
      } else {
        field += ch;
      }
    }
  }
  if (field.length > 0 || row.length > 0) {
    row.push(field.trim());
    lines.push(row);
  }

  const nonEmpty = lines.filter(r => r.some(cell => cell !== ''));
  if (nonEmpty.length === 0) return { headers: [], rows: [] };

  const headers = nonEmpty[0].map((h, idx) => h || `Column_${idx + 1}`);
  const rows = nonEmpty.slice(1).map(r => {
    const obj = {};
    headers.forEach((h, idx) => {
      obj[h] = r[idx] !== undefined ? r[idx] : '';
    });
    return obj;
  });

  return { headers, rows };
}

function toCSV(headers, rows) {
  const esc = v => {
    const s = String(v ?? '');
    return /[",\n\r]/.test(s) ? `"${s.replace(/"/g, '""')}"` : s;
  };
  return [headers.map(esc).join(','), ...rows.map(r => headers.map(h => esc(r[h])).join(','))].join('\n');
}

function downloadFile(filename, content, mime) {
  const blob = new Blob([content], { type: mime });
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = filename;
  a.click();
  URL.revokeObjectURL(url);
}

/* ---------- PROFILING ---------- */
function isNumericValue(v) {
  if (v === '' || v === null || v === undefined) return false;
  const cleaned = String(v).replace(/[$,%\s]/g, '');
  return cleaned !== '' && !isNaN(Number(cleaned));
}

function toNumber(v) {
  return Number(String(v).replace(/[$,%\s]/g, ''));
}

function profileDataset() {
  state.profiles = state.headers.map(col => {
    const values = state.rows.map(r => r[col]);
    const nonEmpty = values.filter(v => v !== '' && v !== null && v !== undefined && String(v).toLowerCase() !== 'null' && String(v).toLowerCase() !== 'na');
    const missing = values.length - nonEmpty.length;
    const numericVals = nonEmpty.filter(isNumericValue).map(toNumber);
    const isNum = nonEmpty.length > 0 && numericVals.length / nonEmpty.length >= 0.8;

    if (isNum && numericVals.length > 0) {
      const sorted = [...numericVals].sort((a, b) => a - b);
      const sum = sorted.reduce((a, b) => a + b, 0);
      const mean = sum / sorted.length;
      const mid = Math.floor(sorted.length / 2);
      const median = sorted.length % 2 ? sorted[mid] : (sorted[mid - 1] + sorted[mid]) / 2;
      return {
        name: col,
        type: 'numeric',
        missing,
        unique: new Set(nonEmpty).size,
        min: sorted[0],
        max: sorted[sorted.length - 1],
        mean,
        median,
        sum
      };
    }

    const freq = {};
    nonEmpty.forEach(v => { freq[v] = (freq[v] || 0) + 1; });
    const topEntry = Object.entries(freq).sort((a, b) => b[1] - a[1])[0];
    return {
      name: col,
      type: 'categorical',
      missing,
      unique: Object.keys(freq).length,
      topValue: topEntry ? topEntry[0] : '—',
      topCount: topEntry ? topEntry[1] : 0
    };
  });
}

function countDuplicates() {
  const seen = new Set();
  let dupes = 0;
  state.rows.forEach(r => {
    const key = state.headers.map(h => r[h]).join('\u0001');
    if (seen.has(key)) dupes++;
    else seen.add(key);
  });
  return dupes;
}

/* ---------- LOAD DATASET ---------- */
function loadCSVText(text, name) {
  const parsed = parseCSV(text);
  if (!parsed.headers.length) {
    alert('Could not parse CSV. Please check the file format.');
    return;
  }
  state.datasetName = name;
  state.headers = parsed.headers;
  state.rows = parsed.rows;
  state.history = [];
  state.explorer.page = 1;
  state.explorer.sortCol = null;
  state.explorer.search = '';
  document.getElementById('explorerSearch').value = '';

  refreshAll();
}

function refreshAll() {
  profileDataset();
  updateSidebarAndKPIs();
  renderOverviewChart();
  renderColumnProfile();
  renderPromptChips();
  renderExplorer();
  populateChartSelectors();
  renderStudioChart();
  populatePredictSelectors();
  renderPredictionsPage();
}

function updateSidebarAndKPIs() {
  const totalRows = state.rows.length;
  const totalCols = state.headers.length;
  const totalCells = totalRows * totalCols;
  const totalMissing = state.profiles.reduce((s, p) => s + p.missing, 0);
  const completeness = totalCells ? (((totalCells - totalMissing) / totalCells) * 100).toFixed(1) : '100.0';
  const dupes = countDuplicates();
  const numCount = state.profiles.filter(p => p.type === 'numeric').length;

  document.getElementById('activeDatasetName').textContent = state.datasetName;
  document.getElementById('activeDatasetMeta').textContent = `${totalRows.toLocaleString()} rows · ${totalCols} columns`;

  document.getElementById('kpiRows').textContent = totalRows.toLocaleString();
  document.getElementById('kpiCols').textContent = totalCols;
  document.getElementById('kpiColsMeta').textContent = `${numCount} numeric · ${totalCols - numCount} text`;
  document.getElementById('kpiHealth').textContent = `${completeness}%`;
  document.getElementById('kpiMissingMeta').textContent = `${totalMissing.toLocaleString()} missing cells`;
  document.getElementById('kpiDupes').textContent = dupes.toLocaleString();
}

function renderColumnProfile() {
  const tbody = document.getElementById('columnProfileBody');
  tbody.innerHTML = state.profiles.map(p => {
    const tag = p.type === 'numeric'
      ? '<span class="tag tag-num">Numeric</span>'
      : '<span class="tag tag-cat">Text</span>';
    const summary = p.type === 'numeric'
      ? `avg ${p.mean.toFixed(2)} · [${p.min.toFixed(1)} .. ${p.max.toFixed(1)}]`
      : `${p.unique} unique · top: ${escapeHtml(p.topValue)}`;
    return `<tr>
      <td><strong>${escapeHtml(p.name)}</strong></td>
      <td>${tag}</td>
      <td>${p.missing > 0 ? `<span class="tag tag-warn">${p.missing}</span>` : '0'}</td>
      <td style="color: var(--text-muted);">${summary}</td>
    </tr>`;
  }).join('');
}

function renderOverviewChart() {
  const ctx = document.getElementById('overviewChart');
  if (state.charts.overview) state.charts.overview.destroy();

  const labelCol = state.profiles.find(p => p.type === 'categorical')?.name || state.headers[0];
  const valueCol = state.profiles.find(p => p.type === 'numeric')?.name;

  if (!valueCol) {
    document.getElementById('overviewChartSub').textContent = 'No numeric column detected';
    return;
  }

  document.getElementById('overviewChartSub').textContent = `${valueCol} by ${labelCol} (Top 12)`;
  const slice = state.rows.slice(0, 12);
  const labels = slice.map(r => r[labelCol]);
  const data = slice.map(r => (isNumericValue(r[valueCol]) ? toNumber(r[valueCol]) : 0));

  state.charts.overview = new Chart(ctx, {
    type: 'bar',
    data: {
      labels,
      datasets: [{
        label: valueCol,
        data,
        backgroundColor: '#2563eb',
        borderRadius: 6
      }]
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      plugins: { legend: { display: false } },
      scales: {
        x: { ticks: { color: '#475569' }, grid: { display: false } },
        y: { ticks: { color: '#475569' }, grid: { color: '#f1f5f9' } }
      }
    }
  });
}

/* ---------- NATURAL-LANGUAGE CSV QUERY ENGINE ---------- */
function findColumnInQuery(q) {
  const lower = q.toLowerCase();
  const sorted = [...state.headers].sort((a, b) => b.length - a.length);
  for (const h of sorted) {
    if (lower.includes(h.toLowerCase())) return h;
  }
  return null;
}

function executeNaturalQuery(rawQuery) {
  const q = rawQuery.trim();
  const lower = q.toLowerCase();

  if (!q) return { text: 'Please enter or speak a question about your CSV.', rows: [] };

  // 0. Predictions & Forecasts (Stocks, Weather/AQI, or Generic Trend)
  if (/\b(predict|prediction|forecast|upcoming|chance|chances|invest|buy|recommend|which stock|best stock|next weather|smog chance)\b/.test(lower)) {
    const domain = detectDatasetDomain();
    if (domain === 'stocks') {
      const picks = computeStockRecommendations();
      const top = picks[0];
      return {
        text: top
          ? `Based on recent momentum, volume, and risk scores, the top educational stock pick is ${top.Symbol} (${top.Sector}) with a score of ${top.Score}/100, ${top.ChangePct >= 0 ? '+' : ''}${top.ChangePct}% momentum, and projected next price around ${top.ProjectedNext}. Signal: ${top.Signal}.`
          : 'Could not compute stock predictions from the current dataset.',
        rows: picks.slice(0, 6),
        customHeaders: ['Symbol', 'Sector', 'Close', 'ChangePct', 'Score', 'ProjectedNext', 'Signal']
      };
    }
    if (domain === 'weather') {
      const wf = computeWeatherForecast();
      return {
        text: `Based on the last ${state.rows.length} weather/AQI records, the predicted next-day AQI is ${wf.nextAqi} (${wf.outlook}). Estimated chances: ${wf.smogChance}% unhealthy smog risk, ${wf.fogChance}% fog/haze chance (humidity ~${wf.nextHumidity}%), and ${wf.cleanChance}% clean-air chance. Expected temperature: ~${wf.nextTemp}°C.`,
        rows: wf.stationRows,
        customHeaders: ['Station', 'LastAQI', 'PredictedAQI', 'Trend', 'SmogChance', 'Outlook']
      };
    }
    const col = findColumnInQuery(q) || state.profiles.find(p => p.type === 'numeric')?.name;
    if (col) {
      const vals = state.rows.map(r => r[col]).filter(isNumericValue).map(toNumber);
      const fc = computeLinearForecast(vals, 3);
      return {
        text: `Forecast for ${col} based on ${vals.length} records: trend is ${fc.direction} (slope ${fc.slope >= 0 ? '+' : ''}${fc.slope.toFixed(2)}/step). Projected next 3 values: ${fc.nextValues.map(v => v.toFixed(2)).join(', ')}.`,
        rows: fc.nextValues.map((v, idx) => ({ Step: `Next +${idx + 1}`, Metric: col, ProjectedValue: Number(v.toFixed(2)), Trend: fc.direction })),
        customHeaders: ['Step', 'Metric', 'ProjectedValue', 'Trend']
      };
    }
  }

  // 1. Columns / Schema
  if (/\b(columns|fields|headers|schema)\b/.test(lower)) {
    return {
      text: `This file (${state.datasetName}) has ${state.headers.length} columns: ${state.headers.join(', ')}.`,
      rows: []
    };
  }

  // 2. Summary / Overview
  if (/\b(summary|summarize|overview|describe|about this file)\b/.test(lower)) {
    const numCols = state.profiles.filter(p => p.type === 'numeric');
    const highlights = numCols.slice(0, 3).map(p => `${p.name} averages ${p.mean.toFixed(2)} (range ${p.min} to ${p.max})`).join('; ');
    return {
      text: `${state.datasetName} has ${state.rows.length} rows and ${state.headers.length} columns. ${highlights || 'All columns are categorical.'}`,
      rows: state.rows.slice(0, 5)
    };
  }

  // 3. Missing / Null values
  if (/\b(missing|null|empty|blank)\b/.test(lower)) {
    const matched = state.rows.filter(r => state.headers.some(h => !r[h] || String(r[h]).trim() === ''));
    return {
      text: matched.length
        ? `Found ${matched.length} rows with at least one missing value.`
        : `Great news — there are 0 missing values in ${state.datasetName}.`,
      rows: matched
    };
  }

  // 4. Group By
  const groupMatch = lower.match(/group\s+by\s+([a-z0-9_\-\s]+?)(?:\s+(average|avg|mean|sum|total|count|max|min)\s+([a-z0-9_\-\s]+))?$/i);
  if (groupMatch) {
    const groupCol = findColumnInQuery(groupMatch[1]) || state.profiles.find(p => p.type === 'categorical')?.name;
    const aggOp = (groupMatch[2] || 'count').toLowerCase();
    const valCol = groupMatch[3] ? findColumnInQuery(groupMatch[3]) : state.profiles.find(p => p.type === 'numeric')?.name;

    if (groupCol) {
      const groups = {};
      state.rows.forEach(r => {
        const key = r[groupCol] || '(empty)';
        if (!groups[key]) groups[key] = [];
        groups[key].push(r);
      });

      const resultRows = Object.entries(groups).map(([k, list]) => {
        const out = { [groupCol]: k, Count: list.length };
        if (valCol && aggOp !== 'count') {
          const nums = list.map(r => r[valCol]).filter(isNumericValue).map(toNumber);
          const sum = nums.reduce((a, b) => a + b, 0);
          if (aggOp === 'sum' || aggOp === 'total') out[`Sum_${valCol}`] = Number(sum.toFixed(2));
          else if (aggOp === 'max') out[`Max_${valCol}`] = nums.length ? Math.max(...nums) : 0;
          else if (aggOp === 'min') out[`Min_${valCol}`] = nums.length ? Math.min(...nums) : 0;
          else out[`Avg_${valCol}`] = nums.length ? Number((sum / nums.length).toFixed(2)) : 0;
        }
        return out;
      });

      return {
        text: `Grouped ${state.rows.length} rows by ${groupCol} into ${resultRows.length} groups.`,
        rows: resultRows,
        customHeaders: Object.keys(resultRows[0] || {})
      };
    }
  }

  // 5. Top N / Bottom N / Highest / Lowest
  const topMatch = lower.match(/\b(top|bottom|highest|lowest|best|worst)\s*(\d+)?\b/);
  if (topMatch) {
    const isBottom = ['bottom', 'lowest', 'worst'].includes(topMatch[1]);
    const n = parseInt(topMatch[2] || '5', 10);
    const col = findColumnInQuery(q) || state.profiles.find(p => p.type === 'numeric')?.name;
    if (col) {
      const sorted = [...state.rows].sort((a, b) => {
        const av = isNumericValue(a[col]) ? toNumber(a[col]) : -Infinity;
        const bv = isNumericValue(b[col]) ? toNumber(b[col]) : -Infinity;
        return isBottom ? av - bv : bv - av;
      }).slice(0, n);
      return {
        text: `Showing the ${isBottom ? 'lowest' : 'top'} ${sorted.length} rows by ${col}.`,
        rows: sorted
      };
    }
  }

  // 6. Numeric Filter (e.g. "where AQI > 150" or "Close >= 200" or "Sector = Technology")
  const filterMatch = q.match(/([a-zA-Z0-9_\-.\s]+?)\s*(>=|<=|!=|=|>|<|contains)\s*['"]?([^'"]+)['"]?$/i);
  if (filterMatch) {
    const col = findColumnInQuery(filterMatch[1]);
    const op = filterMatch[2].toLowerCase();
    const rawVal = filterMatch[3].trim();
    if (col) {
      const numVal = toNumber(rawVal);
      const matched = state.rows.filter(r => {
        const cell = r[col];
        if (op === 'contains') return String(cell).toLowerCase().includes(rawVal.toLowerCase());
        if (op === '=') return String(cell).toLowerCase() === rawVal.toLowerCase() || (isNumericValue(cell) && !isNaN(numVal) && toNumber(cell) === numVal);
        if (op === '!=') return String(cell).toLowerCase() !== rawVal.toLowerCase();
        if (!isNumericValue(cell) || isNaN(numVal)) return false;
        const c = toNumber(cell);
        if (op === '>') return c > numVal;
        if (op === '<') return c < numVal;
        if (op === '>=') return c >= numVal;
        if (op === '<=') return c <= numVal;
        return false;
      });
      return {
        text: `Found ${matched.length} rows where ${col} ${op} ${rawVal}.`,
        rows: matched
      };
    }
  }

  // 7. Aggregations: average, sum, min, max, median, count
  const aggMatch = lower.match(/\b(average|avg|mean|sum|total|min|minimum|max|maximum|median|count)\b/);
  if (aggMatch) {
    const op = aggMatch[1];
    const col = findColumnInQuery(q) || state.profiles.find(p => p.type === 'numeric')?.name;
    if (op === 'count' && !col) {
      return { text: `There are ${state.rows.length} total rows in ${state.datasetName}.`, rows: [] };
    }
    const prof = state.profiles.find(p => p.name === col);
    if (prof && prof.type === 'numeric') {
      if (['average', 'avg', 'mean'].includes(op)) return { text: `The average of ${col} is ${prof.mean.toFixed(2)}.`, rows: [] };
      if (['sum', 'total'].includes(op)) return { text: `The total sum of ${col} is ${prof.sum.toLocaleString(undefined, { maximumFractionDigits: 2 })}.`, rows: [] };
      if (['min', 'minimum'].includes(op)) return { text: `The minimum value of ${col} is ${prof.min}.`, rows: state.rows.filter(r => isNumericValue(r[col]) && toNumber(r[col]) === prof.min) };
      if (['max', 'maximum'].includes(op)) return { text: `The maximum value of ${col} is ${prof.max}.`, rows: state.rows.filter(r => isNumericValue(r[col]) && toNumber(r[col]) === prof.max) };
      if (op === 'median') return { text: `The median of ${col} is ${prof.median.toFixed(2)}.`, rows: [] };
      if (op === 'count') return { text: `${col} has ${state.rows.length - prof.missing} non-empty values.`, rows: [] };
    }
  }

  // 8. Fallback: Full-text search across the entire CSV
  const terms = lower.split(/\s+/).filter(t => t.length > 1 && !['show', 'find', 'get', 'all', 'rows', 'with', 'where', 'for', 'the', 'from', 'file'].includes(t));
  const matched = state.rows.filter(r => {
    const rowStr = state.headers.map(h => String(r[h]).toLowerCase()).join(' ');
    return terms.every(t => rowStr.includes(t));
  });

  if (matched.length > 0) {
    return {
      text: `Found ${matched.length} matching rows for "${q}".`,
      rows: matched
    };
  }

  return {
    text: `No exact matches for "${q}". Try asking: "top 5 by ${state.profiles.find(p => p.type === 'numeric')?.name || state.headers[0]}", "average of ...", "filter where ...", or "summarize this dataset".`,
    rows: []
  };
}

function runUserQuery(queryText) {
  const result = executeNaturalQuery(queryText);
  appendAnswerCard(queryText, result);
  if (document.getElementById('voiceReplyToggle').checked) {
    speakText(result.text);
  }
}

function appendAnswerCard(query, result) {
  const feed = document.getElementById('chatFeed');
  const card = document.createElement('div');
  card.className = 'answer-card';

  const headers = result.customHeaders || state.headers;
  const previewRows = (result.rows || []).slice(0, 20);
  const tableHtml = previewRows.length
    ? `<div class="table-wrap" style="margin-top: 10px;">
        <table>
          <thead><tr>${headers.map(h => `<th>${escapeHtml(h)}</th>`).join('')}</tr></thead>
          <tbody>${previewRows.map(r => `<tr>${headers.map(h => `<td>${escapeHtml(r[h] ?? '')}</td>`).join('')}</tr>`).join('')}</tbody>
        </table>
      </div>
      <div style="display:flex; justify-content:space-between; align-items:center; margin-top:10px; font-size:0.78rem; color:var(--text-muted);">
        <span>Showing ${previewRows.length} of ${result.rows.length} rows</span>
        <button class="btn export-query-btn" style="padding:5px 10px; font-size:0.76rem;">⬇ Export Result CSV</button>
      </div>`
    : '';

  card.innerHTML = `
    <div class="answer-query">You asked: "${escapeHtml(query)}"</div>
    <div class="answer-text">${escapeHtml(result.text)}</div>
    ${tableHtml}
  `;

  const exportBtn = card.querySelector('.export-query-btn');
  if (exportBtn) {
    exportBtn.addEventListener('click', () => {
      downloadFile('query_result.csv', toCSV(headers, result.rows), 'text/csv');
    });
  }

  feed.prepend(card);
}

function renderPromptChips() {
  const numCol = state.profiles.find(p => p.type === 'numeric')?.name || state.headers[0] || 'Value';
  const catCol = state.profiles.find(p => p.type === 'categorical')?.name || state.headers[0] || 'Category';
  const domain = detectDatasetDomain();
  const predictChip = domain === 'stocks'
    ? 'Which stock to invest in?'
    : domain === 'weather'
      ? 'Predict upcoming weather chances'
      : `Forecast next ${numCol}`;
  const prompts = [
    predictChip,
    'Summarize this dataset',
    `Top 5 by ${numCol}`,
    `Average of ${numCol}`,
    `Group by ${catCol} average ${numCol}`,
    'Find missing values'
  ];
  const container = document.getElementById('promptChips');
  container.innerHTML = prompts.map(p => `<button class="chip">${escapeHtml(p)}</button>`).join('');
  container.querySelectorAll('.chip').forEach(btn => {
    btn.addEventListener('click', () => {
      document.getElementById('queryInput').value = btn.textContent;
      runUserQuery(btn.textContent);
    });
  });
}

/* ---------- FREE VOICE AGENT (WEB SPEECH API) ---------- */
function speakText(text) {
  if (!('speechSynthesis' in window)) return;
  window.speechSynthesis.cancel();
  const utter = new SpeechSynthesisUtterance(text);
  utter.rate = 1.03;
  utter.pitch = 1.0;
  window.speechSynthesis.speak(utter);
}

function startVoiceRecognition() {
  const SpeechRecognition = window.SpeechRecognition || window.webkitSpeechRecognition;
  const statusEl = document.getElementById('voiceStatus');
  if (!SpeechRecognition) {
    statusEl.textContent = 'Voice input requires Chrome, Edge, or Safari (Web Speech API not supported in this browser).';
    return;
  }

  if (state.isListening && state.recognition) {
    state.recognition.stop();
    return;
  }

  switchPage('ask');
  const rec = new SpeechRecognition();
  rec.lang = 'en-US';
  rec.interimResults = true;
  rec.maxAlternatives = 1;
  state.recognition = rec;

  const micBtn = document.getElementById('micBtn');
  const quickBtn = document.getElementById('quickVoiceBtn');

  rec.onstart = () => {
    state.isListening = true;
    micBtn.classList.add('listening');
    quickBtn.classList.add('listening');
    micBtn.textContent = '⏹ Listening...';
    statusEl.textContent = 'Listening... speak your question about the CSV now.';
  };

  rec.onresult = event => {
    const transcript = Array.from(event.results).map(r => r[0].transcript).join('');
    document.getElementById('queryInput').value = transcript;
    if (event.results[0].isFinal) {
      statusEl.textContent = `Heard: "${transcript}"`;
      runUserQuery(transcript);
    }
  };

  rec.onerror = event => {
    statusEl.textContent = `Voice error: ${event.error}. Make sure microphone permission is allowed.`;
  };

  rec.onend = () => {
    state.isListening = false;
    micBtn.classList.remove('listening');
    quickBtn.classList.remove('listening');
    micBtn.textContent = '🎙️ Speak';
  };

  rec.start();
}

/* ---------- DATA EXPLORER ---------- */
function getFilteredExplorerRows() {
  const q = state.explorer.search.trim().toLowerCase();
  let list = state.rows;
  if (q) {
    list = list.filter(r => state.headers.some(h => String(r[h]).toLowerCase().includes(q)));
  }
  if (state.explorer.sortCol) {
    const col = state.explorer.sortCol;
    const dir = state.explorer.sortDir === 'asc' ? 1 : -1;
    list = [...list].sort((a, b) => {
      const av = a[col];
      const bv = b[col];
      if (isNumericValue(av) && isNumericValue(bv)) return (toNumber(av) - toNumber(bv)) * dir;
      return String(av).localeCompare(String(bv)) * dir;
    });
  }
  return list;
}

function renderExplorer() {
  const filtered = getFilteredExplorerRows();
  const totalPages = Math.max(1, Math.ceil(filtered.length / state.explorer.pageSize));
  if (state.explorer.page > totalPages) state.explorer.page = totalPages;

  const start = (state.explorer.page - 1) * state.explorer.pageSize;
  const pageRows = filtered.slice(start, start + state.explorer.pageSize);

  document.getElementById('explorerCount').textContent = `${filtered.length.toLocaleString()} matching rows`;
  document.getElementById('pageIndicator').textContent = `Page ${state.explorer.page} of ${totalPages}`;

  const thead = document.getElementById('explorerHead');
  thead.innerHTML = `<tr>${state.headers.map(h => {
    const arrow = state.explorer.sortCol === h ? (state.explorer.sortDir === 'asc' ? ' ↑' : ' ↓') : '';
    return `<th data-col="${escapeHtml(h)}">${escapeHtml(h)}${arrow}</th>`;
  }).join('')}</tr>`;

  thead.querySelectorAll('th').forEach(th => {
    th.addEventListener('click', () => {
      const col = th.getAttribute('data-col');
      if (state.explorer.sortCol === col) {
        state.explorer.sortDir = state.explorer.sortDir === 'asc' ? 'desc' : 'asc';
      } else {
        state.explorer.sortCol = col;
        state.explorer.sortDir = 'asc';
      }
      renderExplorer();
    });
  });

  const tbody = document.getElementById('explorerBody');
  tbody.innerHTML = pageRows.map(r => `<tr>${state.headers.map(h => `<td>${escapeHtml(r[h] ?? '')}</td>`).join('')}</tr>`).join('');
}

/* ---------- VISUAL STUDIO ---------- */
function populateChartSelectors() {
  const xSel = document.getElementById('chartXSelect');
  const ySel = document.getElementById('chartYSelect');
  xSel.innerHTML = state.headers.map(h => `<option value="${escapeHtml(h)}">${escapeHtml(h)}</option>`).join('');
  ySel.innerHTML = state.headers.map(h => `<option value="${escapeHtml(h)}">${escapeHtml(h)}</option>`).join('');

  const firstCat = state.profiles.find(p => p.type === 'categorical')?.name || state.headers[0];
  const firstNum = state.profiles.find(p => p.type === 'numeric')?.name || state.headers[1] || state.headers[0];
  if (firstCat) xSel.value = firstCat;
  if (firstNum) ySel.value = firstNum;
}

function renderStudioChart() {
  const ctx = document.getElementById('studioChart');
  if (state.charts.studio) state.charts.studio.destroy();

  const type = document.getElementById('chartTypeSelect').value;
  const xCol = document.getElementById('chartXSelect').value;
  const yCol = document.getElementById('chartYSelect').value;
  if (!xCol || !yCol) return;

  const slice = state.rows.slice(0, 40);
  const palette = ['#2563eb', '#0ea5e9', '#10b981', '#f59e0b', '#e11d48', '#475569', '#0284c7', '#14b8a6'];

  let config;
  if (type === 'scatter') {
    const pts = slice
      .filter(r => isNumericValue(r[xCol]) && isNumericValue(r[yCol]))
      .map(r => ({ x: toNumber(r[xCol]), y: toNumber(r[yCol]) }));
    config = {
      type: 'scatter',
      data: {
        datasets: [{ label: `${yCol} vs ${xCol}`, data: pts, backgroundColor: '#2563eb', pointRadius: 5 }]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        scales: {
          x: { title: { display: true, text: xCol, color: '#475569' }, ticks: { color: '#475569' }, grid: { color: '#f1f5f9' } },
          y: { title: { display: true, text: yCol, color: '#475569' }, ticks: { color: '#475569' }, grid: { color: '#f1f5f9' } }
        }
      }
    };
  } else if (type === 'doughnut') {
    const counts = {};
    state.rows.forEach(r => {
      const k = r[xCol] || '(empty)';
      counts[k] = (counts[k] || 0) + (isNumericValue(r[yCol]) ? toNumber(r[yCol]) : 1);
    });
    const top = Object.entries(counts).sort((a, b) => b[1] - a[1]).slice(0, 8);
    config = {
      type: 'doughnut',
      data: {
        labels: top.map(t => t[0]),
        datasets: [{ data: top.map(t => t[1]), backgroundColor: palette, borderWidth: 2, borderColor: '#ffffff' }]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: { legend: { position: 'right', labels: { color: '#334155' } } }
      }
    };
  } else {
    config = {
      type,
      data: {
        labels: slice.map(r => r[xCol]),
        datasets: [{
          label: yCol,
          data: slice.map(r => (isNumericValue(r[yCol]) ? toNumber(r[yCol]) : 0)),
          backgroundColor: type === 'line' ? 'rgba(37, 99, 235, 0.1)' : '#2563eb',
          borderColor: '#2563eb',
          borderWidth: 2,
          borderRadius: type === 'bar' ? 6 : 0,
          tension: 0.3,
          fill: type === 'line'
        }]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: { legend: { labels: { color: '#334155' } } },
        scales: {
          x: { ticks: { color: '#475569' }, grid: { display: false } },
          y: { ticks: { color: '#475569' }, grid: { color: '#f1f5f9' } }
        }
      }
    };
  }

  state.charts.studio = new Chart(ctx, config);
}

/* ---------- PREDICTIONS & FORECAST ENGINE ---------- */
function detectDatasetDomain() {
  const lowerHeaders = state.headers.map(h => h.toLowerCase());
  const hasStock = lowerHeaders.some(h => ['symbol', 'ticker', 'stock'].includes(h)) ||
    (lowerHeaders.includes('close') && lowerHeaders.includes('open'));
  if (hasStock) return 'stocks';
  const hasWeather = lowerHeaders.some(h => ['aqi', 'pm25', 'pm2.5', 'tempc', 'temperature', 'humidity'].includes(h));
  if (hasWeather) return 'weather';
  return 'generic';
}

function computeLinearForecast(values, steps = 3) {
  const n = values.length;
  if (n === 0) return { nextValues: [], slope: 0, movingAvg: 0, direction: 'Stable' };
  if (n === 1) return { nextValues: Array(steps).fill(values[0]), slope: 0, movingAvg: values[0], direction: 'Stable' };

  let sumX = 0, sumY = 0, sumXY = 0, sumXX = 0;
  for (let i = 0; i < n; i++) {
    sumX += i;
    sumY += values[i];
    sumXY += i * values[i];
    sumXX += i * i;
  }
  const denom = n * sumXX - sumX * sumX;
  const slope = denom !== 0 ? (n * sumXY - sumX * sumY) / denom : 0;
  const intercept = (sumY - slope * sumX) / n;

  const win = Math.min(5, n);
  const recent = values.slice(n - win);
  const movingAvg = recent.reduce((a, b) => a + b, 0) / win;

  const nextValues = [];
  for (let s = 1; s <= steps; s++) {
    const lin = intercept + slope * (n - 1 + s);
    // Blend 65% linear trend + 35% recent moving average for stability
    const blended = lin * 0.65 + (movingAvg + slope * s) * 0.35;
    nextValues.push(blended);
  }

  const avgAbs = Math.abs(sumY / n) || 1;
  const relSlope = slope / avgAbs;
  const direction = relSlope > 0.015 ? 'Upward ↑' : relSlope < -0.015 ? 'Downward ↓' : 'Stable →';

  return { nextValues, slope, movingAvg, direction };
}

function computeStockRecommendations() {
  const symCol = state.headers.find(h => ['symbol', 'ticker', 'stock', 'name'].includes(h.toLowerCase())) || state.headers[0];
  const secCol = state.headers.find(h => ['sector', 'industry', 'category'].includes(h.toLowerCase()));
  const closeCol = state.headers.find(h => ['close', 'price', 'last'].includes(h.toLowerCase())) || state.profiles.find(p => p.type === 'numeric')?.name;
  const chgCol = state.headers.find(h => ['changepct', 'change', 'return', 'pct'].includes(h.toLowerCase()));
  const volCol = state.headers.find(h => ['volume', 'vol'].includes(h.toLowerCase()));
  const riskCol = state.headers.find(h => ['risk', 'volatility'].includes(h.toLowerCase()));

  const volumes = volCol ? state.rows.map(r => r[volCol]).filter(isNumericValue).map(toNumber) : [];
  const maxVol = volumes.length ? Math.max(...volumes) : 1;

  const scored = state.rows.map(r => {
    const close = closeCol && isNumericValue(r[closeCol]) ? toNumber(r[closeCol]) : 0;
    const chg = chgCol && isNumericValue(r[chgCol]) ? toNumber(r[chgCol]) : 0;
    const vol = volCol && isNumericValue(r[volCol]) ? toNumber(r[volCol]) : 0;
    const riskRaw = riskCol ? String(r[riskCol]).toLowerCase() : 'medium';

    let riskBonus = 15;
    if (riskRaw.includes('low')) riskBonus = 26;
    else if (riskRaw.includes('high')) riskBonus = 6;
    else if (isNumericValue(riskRaw)) riskBonus = Math.max(0, 28 - toNumber(riskRaw) * 0.4);

    const momentumScore = Math.max(0, Math.min(54, 28 + chg * 4.2));
    const liquidityScore = maxVol > 0 ? (vol / maxVol) * 20 : 10;
    const totalScore = Math.round(Math.max(1, Math.min(99, momentumScore + liquidityScore + riskBonus)));

    const projectedNext = Number((close * (1 + (chg * 0.45) / 100)).toFixed(2));
    let signal = 'Watch / Hold';
    if (totalScore >= 68 && chg > 0) signal = 'Strong Pick';
    else if (totalScore < 45 || chg < -2) signal = 'Caution / Avoid';

    return {
      Symbol: r[symCol] || '—',
      Sector: secCol ? (r[secCol] || '—') : 'General',
      Close: close,
      ChangePct: chg,
      Risk: riskCol ? (r[riskCol] || 'Medium') : 'Medium',
      Score: totalScore,
      ProjectedNext: projectedNext,
      Signal: signal
    };
  });

  return scored.sort((a, b) => b.Score - a.Score);
}

function computeWeatherForecast() {
  const aqiCol = state.headers.find(h => h.toLowerCase() === 'aqi') || state.profiles.find(p => p.type === 'numeric')?.name;
  const tempCol = state.headers.find(h => ['tempc', 'temp', 'temperature'].includes(h.toLowerCase()));
  const humCol = state.headers.find(h => ['humidity', 'hum'].includes(h.toLowerCase()));
  const stationCol = state.headers.find(h => ['station', 'city', 'zone', 'location'].includes(h.toLowerCase()));

  const aqiVals = aqiCol ? state.rows.map(r => r[aqiCol]).filter(isNumericValue).map(toNumber) : [];
  const tempVals = tempCol ? state.rows.map(r => r[tempCol]).filter(isNumericValue).map(toNumber) : [];
  const humVals = humCol ? state.rows.map(r => r[humCol]).filter(isNumericValue).map(toNumber) : [];

  const aqiFc = computeLinearForecast(aqiVals, 3);
  const tempFc = computeLinearForecast(tempVals, 3);
  const humFc = computeLinearForecast(humVals, 3);

  const nextAqi = Math.max(10, Math.round(aqiFc.nextValues[0] || 0));
  const nextTemp = tempVals.length ? Number((tempFc.nextValues[0] || 0).toFixed(1)) : null;
  const nextHumidity = humVals.length ? Math.round(Math.max(10, Math.min(100, humFc.nextValues[0] || 55))) : 60;

  const smogChance = Math.max(5, Math.min(98, Math.round(((nextAqi - 80) / 220) * 100)));
  const fogChance = Math.max(5, Math.min(95, Math.round((nextHumidity - 35) * 1.4)));
  const cleanChance = Math.max(2, 100 - smogChance);

  let outlook = 'Moderate Air';
  if (nextAqi >= 250) outlook = 'Hazardous Smog Risk';
  else if (nextAqi >= 180) outlook = 'Very Unhealthy Smog';
  else if (nextAqi >= 140) outlook = 'Unhealthy / Hazy';
  else if (nextAqi <= 100) outlook = 'Good / Clear Air';

  const byStation = {};
  state.rows.forEach(r => {
    const st = stationCol ? (r[stationCol] || 'Overall') : 'Overall';
    if (!byStation[st]) byStation[st] = [];
    if (aqiCol && isNumericValue(r[aqiCol])) byStation[st].push(toNumber(r[aqiCol]));
  });

  const stationRows = Object.entries(byStation).map(([st, vals]) => {
    const fc = computeLinearForecast(vals, 1);
    const last = vals[vals.length - 1] || 0;
    const pred = Math.max(10, Math.round(fc.nextValues[0] || last));
    const chance = Math.max(5, Math.min(98, Math.round(((pred - 80) / 220) * 100)));
    const stOutlook = pred >= 220 ? 'High Smog Alert' : pred >= 150 ? 'Unhealthy' : 'Moderate';
    return {
      Station: st,
      LastAQI: last,
      PredictedAQI: pred,
      Trend: fc.direction,
      SmogChance: `${chance}%`,
      Outlook: stOutlook
    };
  }).sort((a, b) => b.PredictedAQI - a.PredictedAQI);

  return { aqiCol, aqiVals, aqiFc, nextAqi, nextTemp, nextHumidity, smogChance, fogChance, cleanChance, outlook, stationRows };
}

function populatePredictSelectors() {
  const sel = document.getElementById('predictMetricSelect');
  if (!sel) return;
  const numCols = state.profiles.filter(p => p.type === 'numeric').map(p => p.name);
  sel.innerHTML = numCols.map(c => `<option value="${escapeHtml(c)}">${escapeHtml(c)}</option>`).join('');
  const domain = detectDatasetDomain();
  if (domain === 'stocks' && numCols.includes('Close')) sel.value = 'Close';
  else if (domain === 'weather' && numCols.includes('AQI')) sel.value = 'AQI';
  else if (numCols[0]) sel.value = numCols[0];
}

function renderPredictionsPage() {
  const ctx = document.getElementById('predictChart');
  if (!ctx) return;
  if (state.charts.predict) state.charts.predict.destroy();

  const domain = detectDatasetDomain();
  const metricSel = document.getElementById('predictMetricSelect');
  const selectedCol = metricSel && metricSel.value ? metricSel.value : state.profiles.find(p => p.type === 'numeric')?.name;

  const setKpi = (idx, label, val, meta) => {
    document.getElementById(`predKpi${idx}Label`).textContent = label;
    document.getElementById(`predKpi${idx}Val`).textContent = val;
    document.getElementById(`predKpi${idx}Meta`).textContent = meta;
  };

  const thead = document.getElementById('predictTableHead');
  const tbody = document.getElementById('predictTableBody');
  const banner = document.getElementById('predictSummaryBanner');

  if (domain === 'stocks') {
    const picks = computeStockRecommendations();
    const top = picks[0];
    const strongCount = picks.filter(p => p.Signal === 'Strong Pick').length;

    setKpi(1, 'Detected Domain', 'Stock Market', `${state.rows.length} tickers analyzed`);
    setKpi(2, 'Top Stock to Consider', top ? top.Symbol : '—', top ? `${top.Sector} · Score ${top.Score}/100` : '');
    setKpi(3, 'Projected Next Price', top ? `$${top.ProjectedNext}` : '—', top ? `Current: $${top.Close} (${top.ChangePct >= 0 ? '+' : ''}${top.ChangePct}%)` : '');
    setKpi(4, 'Strong Picks Found', `${strongCount} / ${picks.length}`, 'Momentum + Volume + Risk Score');

    document.getElementById('predictChartTitle').textContent = 'Stock Investment Readiness Score (0–100)';
    document.getElementById('predictChartSub').textContent = 'Ranked by recent momentum, trading liquidity, and risk profile';
    document.getElementById('predictTableTitle').textContent = 'Stock Pick Rankings & Next-Session Projections';
    document.getElementById('predictTableSub').textContent = 'Educational DSA ranking to identify strongest candidates vs. high-risk dips';

    banner.innerHTML = top
      ? `<strong>Top Insight:</strong> <strong>${escapeHtml(top.Symbol)}</strong> (${escapeHtml(top.Sector)}) leads with a readiness score of <strong>${top.Score}/100</strong> and <strong>${top.ChangePct >= 0 ? '+' : ''}${top.ChangePct}%</strong> recent momentum. Projected next-session price: <strong>$${top.ProjectedNext}</strong>.`
      : 'Upload a stock CSV to generate recommendations.';

    state.charts.predict = new Chart(ctx, {
      type: 'bar',
      data: {
        labels: picks.slice(0, 12).map(p => p.Symbol),
        datasets: [{
          label: 'Readiness Score (0-100)',
          data: picks.slice(0, 12).map(p => p.Score),
          backgroundColor: picks.slice(0, 12).map(p => p.Signal === 'Strong Pick' ? '#059669' : p.Signal === 'Caution / Avoid' ? '#e11d48' : '#2563eb'),
          borderRadius: 6
        }]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: { legend: { display: false } },
        scales: {
          x: { ticks: { color: '#475569' }, grid: { display: false } },
          y: { min: 0, max: 100, ticks: { color: '#475569' }, grid: { color: '#f1f5f9' } }
        }
      }
    });

    thead.innerHTML = '<tr><th>Rank</th><th>Symbol</th><th>Sector</th><th>Last Close</th><th>Change %</th><th>Projected Next</th><th>Score</th><th>Signal</th></tr>';
    tbody.innerHTML = picks.map((p, i) => {
      const tagClass = p.Signal === 'Strong Pick' ? 'tag-cat' : p.Signal === 'Caution / Avoid' ? 'tag-danger' : 'tag-warn';
      return `<tr>
        <td><strong>#${i + 1}</strong></td>
        <td><strong>${escapeHtml(p.Symbol)}</strong></td>
        <td>${escapeHtml(p.Sector)}</td>
        <td>$${p.Close}</td>
        <td style="color:${p.ChangePct >= 0 ? 'var(--emerald)' : 'var(--rose)'}; font-weight:600;">${p.ChangePct >= 0 ? '+' : ''}${p.ChangePct}%</td>
        <td><strong>$${p.ProjectedNext}</strong></td>
        <td><strong>${p.Score}/100</strong></td>
        <td><span class="tag ${tagClass}">${p.Signal}</span></td>
      </tr>`;
    }).join('');
    return;
  }

  if (domain === 'weather') {
    const wf = computeWeatherForecast();
    const targetVals = selectedCol ? state.rows.map(r => r[selectedCol]).filter(isNumericValue).map(toNumber) : wf.aqiVals;
    const targetFc = computeLinearForecast(targetVals, 3);

    setKpi(1, 'Detected Domain', 'Weather & AQI', `${state.rows.length} recent readings`);
    setKpi(2, 'Next-Day AQI Forecast', `${wf.nextAqi} AQI`, wf.outlook);
    setKpi(3, 'Upcoming Smog Chance', `${wf.smogChance}%`, `Fog/Haze: ${wf.fogChance}% · Clean Air: ${wf.cleanChance}%`);
    setKpi(4, 'Expected Temp / Hum', wf.nextTemp !== null ? `${wf.nextTemp}°C` : `${wf.nextHumidity}%`, `Humidity ~${wf.nextHumidity}% · Trend ${wf.aqiFc.direction}`);

    document.getElementById('predictChartTitle').textContent = `Historical ${selectedCol || 'AQI'} + Next-3-Period Forecast`;
    document.getElementById('predictChartSub').textContent = 'Solid line shows past records; dashed line projects upcoming values';
    document.getElementById('predictTableTitle').textContent = 'Station-by-Station Upcoming Weather & Smog Chances';
    document.getElementById('predictTableSub').textContent = 'Predicted next AQI reading and smog probability per monitoring station';

    banner.innerHTML = `<strong>Upcoming Weather &amp; Air Quality Outlook:</strong> Next-day AQI is projected around <strong>${wf.nextAqi}</strong> (<strong>${wf.outlook}</strong>). Estimated chances: <strong>${wf.smogChance}%</strong> unhealthy smog, <strong>${wf.fogChance}%</strong> fog/haze (humidity ~${wf.nextHumidity}%), and <strong>${wf.cleanChance}%</strong> clear-air chance${wf.nextTemp !== null ? `, with temperature near <strong>${wf.nextTemp}°C</strong>` : ''}.`;

    const histSlice = targetVals.slice(-12);
    const labels = [...histSlice.map((_, i) => `Rec ${i + 1}`), 'Next +1', 'Next +2', 'Next +3'];
    const actualSeries = [...histSlice, null, null, null];
    const forecastSeries = [...Array(Math.max(0, histSlice.length - 1)).fill(null), histSlice[histSlice.length - 1], ...targetFc.nextValues.map(v => Number(v.toFixed(1)))];

    state.charts.predict = new Chart(ctx, {
      type: 'line',
      data: {
        labels,
        datasets: [
          { label: `Actual ${selectedCol || 'AQI'}`, data: actualSeries, borderColor: '#2563eb', backgroundColor: 'rgba(37, 99, 235, 0.08)', fill: true, tension: 0.3, borderWidth: 2 },
          { label: 'Predicted Forecast', data: forecastSeries, borderColor: '#059669', borderDash: [6, 4], tension: 0.3, borderWidth: 2.5, pointRadius: 4 }
        ]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: { legend: { labels: { color: '#334155' } } },
        scales: {
          x: { ticks: { color: '#475569' }, grid: { display: false } },
          y: { ticks: { color: '#475569' }, grid: { color: '#f1f5f9' } }
        }
      }
    });

    thead.innerHTML = '<tr><th>Station</th><th>Last AQI</th><th>Predicted Next AQI</th><th>Trend</th><th>Smog Chance</th><th>Outlook</th></tr>';
    tbody.innerHTML = wf.stationRows.map(s => {
      const tagClass = s.PredictedAQI >= 220 ? 'tag-danger' : s.PredictedAQI >= 150 ? 'tag-warn' : 'tag-cat';
      return `<tr>
        <td><strong>${escapeHtml(s.Station)}</strong></td>
        <td>${s.LastAQI}</td>
        <td><strong>${s.PredictedAQI}</strong></td>
        <td>${s.Trend}</td>
        <td><strong>${s.SmogChance}</strong></td>
        <td><span class="tag ${tagClass}">${s.Outlook}</span></td>
      </tr>`;
    }).join('');
    return;
  }

  // Generic numeric CSV forecast
  if (!selectedCol) {
    banner.textContent = 'Upload a CSV with at least one numeric column to generate trend forecasts.';
    thead.innerHTML = '';
    tbody.innerHTML = '';
    return;
  }
  const vals = state.rows.map(r => r[selectedCol]).filter(isNumericValue).map(toNumber);
  const fc = computeLinearForecast(vals, 3);
  setKpi(1, 'Detected Domain', 'General CSV', `${vals.length} numeric records`);
  setKpi(2, `Next ${selectedCol}`, fc.nextValues[0] !== undefined ? fc.nextValues[0].toFixed(2) : '—', 'Projected next step');
  setKpi(3, 'Trend Direction', fc.direction, `Slope: ${fc.slope >= 0 ? '+' : ''}${fc.slope.toFixed(2)} / step`);
  setKpi(4, 'Recent Moving Avg', fc.movingAvg.toFixed(2), 'Last 5 records');

  document.getElementById('predictChartTitle').textContent = `${selectedCol} — Historical vs. Next-3 Forecast`;
  document.getElementById('predictChartSub').textContent = 'Blended Linear Trend + Sliding Window Moving Average';
  document.getElementById('predictTableTitle').textContent = `Upcoming Projections for ${selectedCol}`;
  document.getElementById('predictTableSub').textContent = 'Next 3 projected steps based on your recent records';
  banner.innerHTML = `<strong>Forecast Summary:</strong> <strong>${escapeHtml(selectedCol)}</strong> shows a <strong>${fc.direction}</strong> trend (recent 5-record average: <strong>${fc.movingAvg.toFixed(2)}</strong>).`;

  const histSlice = vals.slice(-15);
  const labels = [...histSlice.map((_, i) => `Row ${i + 1}`), 'Next +1', 'Next +2', 'Next +3'];
  const actualSeries = [...histSlice, null, null, null];
  const forecastSeries = [...Array(Math.max(0, histSlice.length - 1)).fill(null), histSlice[histSlice.length - 1], ...fc.nextValues.map(v => Number(v.toFixed(2)))];

  state.charts.predict = new Chart(ctx, {
    type: 'line',
    data: {
      labels,
      datasets: [
        { label: `Actual ${selectedCol}`, data: actualSeries, borderColor: '#2563eb', backgroundColor: 'rgba(37, 99, 235, 0.08)', fill: true, tension: 0.3, borderWidth: 2 },
        { label: 'Predicted', data: forecastSeries, borderColor: '#059669', borderDash: [6, 4], tension: 0.3, borderWidth: 2.5, pointRadius: 4 }
      ]
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      plugins: { legend: { labels: { color: '#334155' } } },
      scales: {
        x: { ticks: { color: '#475569' }, grid: { display: false } },
        y: { ticks: { color: '#475569' }, grid: { color: '#f1f5f9' } }
      }
    }
  });

  thead.innerHTML = '<tr><th>Horizon</th><th>Metric</th><th>Projected Value</th><th>Trend</th></tr>';
  tbody.innerHTML = fc.nextValues.map((v, i) => `<tr>
    <td><strong>Next +${i + 1}</strong></td>
    <td>${escapeHtml(selectedCol)}</td>
    <td><strong>${v.toFixed(2)}</strong></td>
    <td><span class="tag tag-num">${fc.direction}</span></td>
  </tr>`).join('');
}

/* ---------- DATA CLEANING ---------- */
function saveSnapshot() {
  state.history.push(state.rows.map(r => ({ ...r })));
}

function logClean(msg) {
  document.getElementById('cleanLog').textContent = msg;
}

/* ---------- NAVIGATION ---------- */
const PAGE_TITLES = {
  overview: 'Overview',
  ask: 'Ask Data & Voice AI',
  explorer: 'Data Explorer',
  charts: 'Visual Studio',
  predict: 'Predictions & Forecast',
  clean: 'Data Prep & Export'
};

function switchPage(pageId) {
  document.querySelectorAll('.page-view').forEach(el => el.classList.remove('active'));
  document.querySelectorAll('.nav-item').forEach(el => el.classList.remove('active'));

  const target = document.getElementById(`page-${pageId}`);
  const navBtn = document.querySelector(`.nav-item[data-page="${pageId}"]`);
  if (target) target.classList.add('active');
  if (navBtn) navBtn.classList.add('active');
  document.getElementById('pageTitle').textContent = PAGE_TITLES[pageId] || 'DataForge Studio';
}

function escapeHtml(str) {
  return String(str).replace(/[&<>"']/g, m => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[m]));
}

/* ---------- EVENT WIRING ---------- */
document.addEventListener('DOMContentLoaded', () => {
  // Sidebar nav
  document.querySelectorAll('.nav-item').forEach(btn => {
    btn.addEventListener('click', () => switchPage(btn.dataset.page));
  });

  // Sample selector
  document.getElementById('sampleSelector').addEventListener('change', e => {
    const key = e.target.value;
    loadCSVText(SAMPLE_CSVS[key], `${key}_sample.csv`);
  });

  // File upload
  const handleFile = file => {
    if (!file) return;
    const reader = new FileReader();
    reader.onload = ev => loadCSVText(ev.target.result, file.name);
    reader.readAsText(file);
  };

  document.getElementById('csvFileInput').addEventListener('change', e => handleFile(e.target.files[0]));

  // Dropzone
  const dz = document.getElementById('dropzone');
  dz.addEventListener('click', () => document.getElementById('csvFileInput').click());
  dz.addEventListener('dragover', e => { e.preventDefault(); dz.classList.add('dragover'); });
  dz.addEventListener('dragleave', () => dz.classList.remove('dragover'));
  dz.addEventListener('drop', e => {
    e.preventDefault();
    dz.classList.remove('dragover');
    handleFile(e.dataTransfer.files[0]);
  });

  // Ask & Voice AI
  document.getElementById('runQueryBtn').addEventListener('click', () => {
    runUserQuery(document.getElementById('queryInput').value);
  });
  document.getElementById('queryInput').addEventListener('keydown', e => {
    if (e.key === 'Enter') runUserQuery(e.target.value);
  });
  document.getElementById('micBtn').addEventListener('click', startVoiceRecognition);
  document.getElementById('quickVoiceBtn').addEventListener('click', startVoiceRecognition);
  document.getElementById('stopSpeakBtn').addEventListener('click', () => {
    if ('speechSynthesis' in window) window.speechSynthesis.cancel();
  });

  // Explorer controls
  document.getElementById('explorerSearch').addEventListener('input', e => {
    state.explorer.search = e.target.value;
    state.explorer.page = 1;
    renderExplorer();
  });
  document.getElementById('explorerPageSize').addEventListener('change', e => {
    state.explorer.pageSize = parseInt(e.target.value, 10);
    state.explorer.page = 1;
    renderExplorer();
  });
  document.getElementById('prevPageBtn').addEventListener('click', () => {
    if (state.explorer.page > 1) { state.explorer.page--; renderExplorer(); }
  });
  document.getElementById('nextPageBtn').addEventListener('click', () => {
    state.explorer.page++;
    renderExplorer();
  });
  document.getElementById('exportFilteredBtn').addEventListener('click', () => {
    downloadFile(`filtered_${state.datasetName}`, toCSV(state.headers, getFilteredExplorerRows()), 'text/csv');
  });

  // Chart Studio
  document.getElementById('renderChartBtn').addEventListener('click', renderStudioChart);
  document.getElementById('chartTypeSelect').addEventListener('change', renderStudioChart);

  // Predictions metric selector
  const predSel = document.getElementById('predictMetricSelect');
  if (predSel) predSel.addEventListener('change', renderPredictionsPage);

  // Data Cleaning
  document.getElementById('btnRemoveDupes').addEventListener('click', () => {
    saveSnapshot();
    const seen = new Set();
    const before = state.rows.length;
    state.rows = state.rows.filter(r => {
      const key = state.headers.map(h => r[h]).join('\u0001');
      if (seen.has(key)) return false;
      seen.add(key);
      return true;
    });
    logClean(`Removed ${before - state.rows.length} duplicate row(s).`);
    refreshAll();
  });

  document.getElementById('btnFillMissing').addEventListener('click', () => {
    saveSnapshot();
    let filled = 0;
    state.profiles.forEach(p => {
      const fillVal = p.type === 'numeric' ? p.mean.toFixed(2) : p.topValue;
      state.rows.forEach(r => {
        if (!r[p.name] || String(r[p.name]).trim() === '') {
          r[p.name] = fillVal;
          filled++;
        }
      });
    });
    logClean(`Filled ${filled} missing cell(s) using column mean/mode.`);
    refreshAll();
  });

  document.getElementById('btnTrimSpaces').addEventListener('click', () => {
    saveSnapshot();
    state.rows.forEach(r => {
      state.headers.forEach(h => {
        if (typeof r[h] === 'string') r[h] = r[h].trim().replace(/\s+/g, ' ');
      });
    });
    logClean('Trimmed extra whitespace across all cells.');
    refreshAll();
  });

  document.getElementById('btnUndoClean').addEventListener('click', () => {
    if (!state.history.length) {
      logClean('Nothing to undo.');
      return;
    }
    state.rows = state.history.pop();
    logClean('Reverted last cleaning step.');
    refreshAll();
  });

  document.getElementById('btnDownloadCsv').addEventListener('click', () => {
    downloadFile(`cleaned_${state.datasetName}`, toCSV(state.headers, state.rows), 'text/csv');
  });
  document.getElementById('btnDownloadJson').addEventListener('click', () => {
    downloadFile(state.datasetName.replace(/\.csv$/i, '') + '.json', JSON.stringify(state.rows, null, 2), 'application/json');
  });

  // Initial load
  loadCSVText(SAMPLE_CSVS.stocks, 'stocks_sample.csv');
});

