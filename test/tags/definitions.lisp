(defun brew (leaves water)
  ;;   ^ definition.function
  (steep leaves water))
  ;; ^ reference.call

(defclass teapot (vessel)
  ;;      ^ definition.class
  ((lid :initarg :lid)))

(make-instance 'teapot)
;; ^ reference.call
;;              ^ reference.class
