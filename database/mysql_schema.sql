CREATE TABLE IF NOT EXISTS tree_items (
    id BIGINT AUTO_INCREMENT PRIMARY KEY,
    parent_id BIGINT NULL,
    item_type VARCHAR(4) NOT NULL,
    name VARCHAR(255) NOT NULL,
    value DOUBLE NULL,
    sort_order INTEGER NOT NULL DEFAULT 0,
    INDEX tree_items_parent_index (parent_id, sort_order),
    CONSTRAINT tree_items_parent_fk
        FOREIGN KEY (parent_id) REFERENCES tree_items(id) ON DELETE CASCADE,
    CONSTRAINT tree_items_type_check
        CHECK (item_type IN ('node', 'leaf')),
    CONSTRAINT tree_items_value_check
        CHECK (
            (item_type = 'node' AND value IS NULL)
            OR (item_type = 'leaf' AND value IS NOT NULL)
        )
);
