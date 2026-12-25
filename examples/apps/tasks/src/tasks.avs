/* light-dark() takes its first color in a light system and its second in a dark one. */
:root {
  color-scheme: light dark;
  --paper: light-dark(#f6f5fb, #16141f);
  --card: light-dark(white, #211e2e);
  --ink: light-dark(#1e1b2e, #ece9f7);
  --quiet: light-dark(#6d6885, #9a94b5);
  --accent: #7c5cd6;
}

body {
  display: grid;
  grid-template-columns: 220px 1fr;
  height: 100vh;
  margin: 0;
  font: 15px/1.5 system-ui, sans-serif;
  color: var(--ink);
  background: var(--paper);
}

/* The lists on the left. */
aside {
  display: flex;
  flex-direction: column;
  padding: 24px 16px;
  color: white;
  background: linear-gradient(160deg, #7c5cd6, #4a2f9e);

  h1 { margin: 0 8px 16px; font-size: 24px; }

  nav button {
    display: flex;
    justify-content: space-between;
    width: 100%;
    padding: 8px;
    border: none;
    border-radius: 8px;
    font: inherit;
    color: inherit;
    background: none;
    transition: background 0.15s;

    &:hover { background: rgb(255 255 255 / 0.12); }
    &.on { background: rgb(255 255 255 / 0.22); }
  }
}

.done-part {
  display: grid;
  place-items: center;
  margin: auto auto 0;

  > * { grid-area: 1 / 1; }
  svg { width: 120px; transform: rotate(-90deg); }
  circle { fill: none; stroke-width: 9; stroke: rgb(255 255 255 / 0.2); }
  .part { stroke: white; stroke-linecap: round; stroke-dasharray: 0 100; transition: stroke-dasharray 0.4s ease-out; }
  output { font-size: 22px; font-weight: 600; }
}

/* The tasks. */
main {
  padding: 24px;
  overflow: auto;
}

form {
  display: flex;
  gap: 8px;
  margin-bottom: 16px;

  > * { padding: 9px 12px; border: 1px solid light-dark(#d9d5ea, #3a3550); border-radius: 8px; font: inherit; color: inherit; background: var(--card); }
  input { flex: 1; }
  :focus-visible { outline: 2px solid var(--accent); outline-offset: 1px; }
  .main { border-color: var(--accent); color: white; background: var(--accent); }
}

#tasks {
  display: grid;
  gap: 8px;
  margin: 0;
  padding: 0;
  list-style: none;

  li {
    display: flex;
    align-items: center;
    gap: 12px;
    padding: 12px 14px;
    border-radius: 10px;
    background: var(--card);
    box-shadow: 0 1px 3px rgb(30 20 80 / 0.12);
  }

  label { flex: 1; display: flex; align-items: center; gap: 10px; }
  input { margin: 0; accent-color: var(--accent); }
  li:has(:checked) span { color: var(--quiet); text-decoration: line-through; }

  mark {
    padding: 1px 10px;
    border-radius: 99px;
    font-size: 12px;
    color: var(--label);
    background: color-mix(in srgb, var(--label) 16%, transparent);
  }

  .remove { border: none; font-size: 18px; color: var(--quiet); background: none; opacity: 0; }
  li:hover .remove, .remove:focus-visible { opacity: 1; }
}

#empty { text-align: center; color: var(--quiet); }
