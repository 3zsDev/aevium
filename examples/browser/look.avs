/* The browser window: the bar on top, the page below it. */
body { margin: 0; }
#__chrome, #__status { font-family: sans-serif; }
#__chrome { display: flex; gap: 4px; height: 28px; padding: 4px; background-color: #e8e8ec; border-bottom: 1px solid #b0b0b8; align-items: center; }
#__chrome button { padding: 2px 8px; }
#__url { flex-grow: 1; padding: 3px 6px; }
#__view { height: 400px; overflow: auto; background-color: white; }
#__status { height: 16px; line-height: 16px; padding: 2px 6px; font-size: 12px; white-space: nowrap; overflow: hidden; color: #505058; background-color: #e8e8ec; border-top: 1px solid #b0b0b8; }
