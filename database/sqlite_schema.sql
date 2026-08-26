CREATE TABLE IF NOT EXISTS tree_items (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    parent_id INTEGER NULL REFERENCES tree_items(id) ON DELETE CASCADE,
    item_type TEXT NOT NULL CHECK (item_type IN ('node', 'leaf')),
    name TEXT NOT NULL,
    value REAL NULL,
    sort_order INTEGER NOT NULL DEFAULT 0,
    CHECK (
        (item_type = 'node' AND value IS NULL)
        OR (item_type = 'leaf' AND value IS NOT NULL)
    )
);

CREATE INDEX IF NOT EXISTS tree_items_parent_index
    ON tree_items(parent_id, sort_order);
