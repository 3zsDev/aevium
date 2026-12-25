/* shop.avs: the shop's STYLE. It is plain CSS; the file ends in .avs so that Aevium knows it is a style of an
 * Aevium site. `av build` copies it to dist/shop.css. */

/* Colors with names. */
/* Custom properties, read with var(--name) below. */
:root {
  --accent: #7C5CD6;   /* purple */
  --ink: #1E1B2E;      /* almost black */
  --paper: #FFFFFF;
}

/* The page. */
body {
  margin: 0;
  font: 16px/1.5 system-ui, sans-serif;
  color: var(--ink);
  background: var(--paper);
}

header {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 16px;
  background: var(--ink);
  color: var(--paper);
}

header h1 {
  margin: 0;
  font-size: 24px;
}

header a {
  color: var(--paper);
  margin-left: 16px;
  text-decoration: none;
}

header a:hover {
  color: #beadeb;      /* the accent, lighter */
}

header a.cart {
  font-weight: bold;
}

/* The products. */
.grid {
  display: grid;
  grid-template-columns: repeat(3, 1fr);
  gap: 16px;
  padding: 32px;
}

/* Narrow screens: one product per row. */
@media (width < 600px) {
  .grid {
    grid-template-columns: 1fr;
    padding: 8px;
  }
}

.product {
  border: 1px solid #d0cde1;
  border-radius: 12px;
  padding: 16px;
  background: var(--paper);
  text-align: center;
}

.product img {
  width: 100%;
  border-radius: 8px;
}

.product .price {
  color: var(--accent);
  font-weight: bold;
}

.product button {
  border-radius: 999px;   /* round ends */
  padding: 16px;
  cursor: pointer;
  background: var(--accent);
  color: var(--paper);
  border: none;
}

.product button:hover {
  background: #5b33cc;    /* the accent, darker */
}

.product button:disabled {
  opacity: 0.5;
}

/* The rest. */
.hours .closed {
  color: gray;
}

#message {
  color: var(--accent);
}

/* Dark screens. */
@media (prefers-color-scheme: dark) {
  body {
    background: var(--ink);
    color: var(--paper);
  }

  .product {
    background: #332e4e;
  }
}
