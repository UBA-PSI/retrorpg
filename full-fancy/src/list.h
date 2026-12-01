/**
 * @file list.h
 * @brief Generische verkettete Liste
 *
 * Diese Liste verwendet void* und kann dadurch beliebige Daten speichern:
 * - Entities (wie in diesem Spiel)
 * - Strings
 * - Zahlen
 * - Andere Strukturen
 *
 * Der Trick: void* ist ein "Pointer auf irgendetwas". Er kann auf jeden
 * beliebigen Typ zeigen, aber wir muessen wissen, was drin ist,
 * wenn wir die Daten verwenden wollen.
 */

#ifndef LIST_H
#define LIST_H

/*
 * ============================================================================
 * NODE-STRUKTUR
 * ============================================================================
 *
 * Ein "Node" (Knoten) ist ein Element der verketteten Liste.
 * Er enthält:
 * - data: Pointer auf die eigentlichen Daten (void*)
 * - next: Pointer auf den nächsten Node (oder NULL)
 *
 * VISUALISIERUNG:
 *
 *   [Node1] -> [Node2] -> [Node3] -> NULL
 *     |          |          |
 *     v          v          v
 *   [Data1]   [Data2]   [Data3]
 *
 * Der erste Node wird oft "head" genannt und repräsentiert die Liste.
 */

/* WALK-BEGIN: node-struct */
typedef struct Node {
    void *data;           /**< Pointer auf die Daten (beliebiger Typ) */
    struct Node *next;    /**< Pointer auf nächsten Node (oder NULL) */
} Node;
/* WALK-END: node-struct */

/*
 * ============================================================================
 * FUNKTIONS-DEKLARATIONEN
 * ============================================================================
 */

/**
 * Fügt ein neues Element am Anfang der Liste ein.
 *
 * WARUM Node** STATT Node*?
 * -------------------------
 * Wir wollen die Liste selbst modifizieren können.
 *
 * Mit Node* könnten wir nur die Kopie des Pointers ändern:
 *
 *   void add_to_list(Node *list, void *data) {
 *       Node *new = malloc(...);
 *       new->next = list;
 *       list = new;  // Ändert nur die lokale Kopie!
 *   }
 *
 * Mit Node** ändern wir den ORIGINALEN Pointer:
 *
 *   void add_to_list(Node **list, void *data) {
 *       Node *new = malloc(...);
 *       new->next = *list;
 *       *list = new;  // Ändert den Original-Pointer!
 *   }
 *
 * VISUALISIERUNG:
 *
 *   Vorher: list -> [Node1] -> [Node2] -> NULL
 *   Nachher: list -> [NewNode] -> [Node1] -> [Node2] -> NULL
 *
 * @param list Pointer auf den Listenhead-Pointer
 * @param data Pointer auf die einzufügenden Daten
 */
void add_to_list(Node **list, void *data);

/**
 * Löscht ein Element aus der Liste.
 *
 * WICHTIG: Diese Funktion gibt NUR den Node frei, NICHT die Daten!
 * Die Daten gibt der Aufrufer danach frei (erst aushängen, dann freigeben).
 *
 * @param list Pointer auf den Listenhead-Pointer
 * @param target Pointer auf die zu löschenden Daten (zum Vergleichen)
 */
void delete_from_list(Node **list, void *target);

/**
 * Gibt die gesamte Liste frei.
 *
 * WICHTIG: Diese Funktion gibt nur die NODES frei, nicht die Daten!
 * Die Daten müssen vorher separat freigegeben werden.
 *
 * Beispiel:
 *   // Erst Daten freigeben
 *   Node *curr = list;
 *   while (curr != NULL) {
 *       free(curr->data);  // oder free_entity(curr->data)
 *       curr = curr->next;
 *   }
 *   // Dann Liste freigeben
 *   free_list(&list);
 *
 * @param list Pointer auf den Listenhead-Pointer
 */
void free_list(Node **list);

#endif /* LIST_H */
