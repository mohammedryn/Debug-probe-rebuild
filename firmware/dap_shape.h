#ifndef ARGUS_DAP_SHAPE_H
#define ARGUS_DAP_SHAPE_H
#include "dap.h"

struct dap_shape { size_t request, response; };
bool dap_shape(const uint8_t *, size_t, struct dap_shape *);
bool dap_variable_shape(const uint8_t *, size_t, struct dap_shape *);
bool dap_transfer_shape(const uint8_t *, size_t, struct dap_shape *);
size_t dap_atomic(struct dap *, const uint8_t *, size_t, uint8_t *);

#endif
