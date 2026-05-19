import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

from sklearn.datasets import load_iris
from sklearn.metrics import accuracy_score

from qiskit import QuantumCircuit
from qiskit.quantum_info import SparsePauliOp, Statevector

# hyper params
NUM_CLASSES  = 3
NUM_FEATURES = 4
NUM_QUBITS   = int(np.ceil(np.log2(NUM_FEATURES))) # 2
NUM_LAYERS   = 6
MARGIN       = 0.15
BATCH_SIZE   = 10
LR           = 0.01
TOTAL_ITERS  = 100
TRAIN_SPLIT  = 0.75
RANDOM_STATE = 42

np.random.seed(RANDOM_STATE)

OBSERVABLE = SparsePauliOp("IZ")

# Circuit construction

def amplitude_embed(qc, features):
    """Encode 4-element L2-normalised feature vector via amplitude embedding."""
    padded = np.zeros(2 ** NUM_QUBITS, dtype=complex)
    padded[:len(features)] = features
    norm = np.linalg.norm(padded)
    if norm > 1e-10:
        padded /= norm
    qc.initialize(padded, range(NUM_QUBITS))


def variational_layer(qc, params, layer_idx):
    #Rot(a,b,g) = Rz(a) Ry(b) Rz(g) on each qubit
    base = layer_idx * NUM_QUBITS * 3
    for q in range(NUM_QUBITS):
        a = params[base + q * 3 + 0]
        b = params[base + q * 3 + 1]
        g = params[base + q * 3 + 2]
        qc.rz(a, q)
        qc.ry(b, q)
        qc.rz(g, q)
    for q in range(NUM_QUBITS - 1):
        qc.cx(q, q + 1)
    if NUM_QUBITS >= 2:
        qc.cx(NUM_QUBITS - 1, 0)


def build_circuit(features, params):
    qc = QuantumCircuit(NUM_QUBITS)
    amplitude_embed(qc, features)
    for l in range(NUM_LAYERS):
        variational_layer(qc, params, l)
    return qc


# Expectation value with Statevector
def expectation_value(features, params):
    #Returns <Z_0> in [-1, 1] with statevector simulation
    qc = build_circuit(features, params)
    sv = Statevector(qc)
    return float(sv.expectation_value(OBSERVABLE).real)


# Parameter-shift gradient
def param_shift_grad(features, params):
    grad  = np.zeros_like(params)
    shift = np.pi / 2.0
    for i in range(len(params)):
        p_plus = params.copy()
        p_plus[i] += shift
        p_minus = params.copy()
        p_minus[i] -= shift
        grad[i] = (expectation_value(features, p_plus) - expectation_value(features, p_minus)) / 2.0
    return grad


def score(features, weights, bias):
    return expectation_value(features, weights) + bias


def margin_loss_and_grads(batch_X, batch_y, all_weights, all_biases):
    n  = len(batch_y)
    P  = len(all_weights[0])
    dW = [np.zeros(P) for _ in range(NUM_CLASSES)]
    db = [0.0          for _ in range(NUM_CLASSES)]
    total_loss = 0.0

    for x, y_true in zip(batch_X, batch_y):
        y_true = int(y_true)

        scores_val = [expectation_value(x, all_weights[c]) + all_biases[c] for c in range(NUM_CLASSES)]
        s_true = scores_val[y_true]

        violators = []
        for j in range(NUM_CLASSES):
            if j == y_true:
                continue
            mv = scores_val[j] - s_true + MARGIN
            if mv > 0:
                total_loss += mv
                violators.append(j)

        if violators:
            g_true = param_shift_grad(x, all_weights[y_true])
            dW[y_true] -= g_true * len(violators)
            db[y_true] -= len(violators)
            for j in violators:
                g_j = param_shift_grad(x, all_weights[j])
                dW[j] += g_j
                db[j] += 1.0

    total_loss /= n
    dW = [g / n for g in dW]
    db = [b / n for b in db]
    return total_loss, dW, db


def classify(X_data, all_weights, all_biases):
    predictions = []
    for x in X_data:
        sc = [score(x, all_weights[c], all_biases[c]) for c in range(NUM_CLASSES)]
        predictions.append(int(np.argmax(sc)))
    return np.array(predictions)


# Dataset to train and test
iris   = load_iris()
X_raw  = iris.data.astype(float)
y_all  = iris.target.astype(float)

norms  = np.linalg.norm(X_raw, axis=1, keepdims=True)
X_norm = X_raw / norms

idx     = np.random.permutation(len(y_all))
n_train = int(TRAIN_SPLIT * len(y_all))
X_train, y_train = X_norm[idx[:n_train]], y_all[idx[:n_train]]
X_test,  y_test  = X_norm[idx[n_train:]], y_all[idx[n_train:]]

print(f"Training samples : {len(y_train)}")
print(f"Test samples     : {len(y_test)}")

# Parameters and Adam state
P = NUM_LAYERS * NUM_QUBITS * 3 # 36 per circuit

all_weights = [0.1 * np.random.randn(P) for _ in range(NUM_CLASSES)]
all_biases  = [0.1                      for _ in range(NUM_CLASSES)]

print(f"Params per classifier : {P} weights + 1 bias = {P+1}")
print(f"Total params          : {NUM_CLASSES*(P+1)}\n")

m_w = [np.zeros(P) for _ in range(NUM_CLASSES)]
v_w = [np.zeros(P) for _ in range(NUM_CLASSES)]
m_b = [0.0 for _ in range(NUM_CLASSES)]
v_b = [0.0 for _ in range(NUM_CLASSES)]
BETA1, BETA2, EPS = 0.9, 0.999, 1e-8

# Training
cost_history, train_acc_history, test_acc_history = [], [], []

for it in range(1, TOTAL_ITERS + 1):
    idx_batch = np.random.randint(0, len(y_train), BATCH_SIZE)
    loss, dW, db = margin_loss_and_grads(
        X_train[idx_batch], y_train[idx_batch], all_weights, all_biases
    )

    for c in range(NUM_CLASSES):
        m_w[c] = BETA1*m_w[c] + (1-BETA1)*dW[c]
        v_w[c] = BETA2*v_w[c] + (1-BETA2)*dW[c]**2
        m_b[c] = BETA1*m_b[c] + (1-BETA1)*db[c]
        v_b[c] = BETA2*v_b[c] + (1-BETA2)*db[c]**2

        mw_hat = m_w[c]/(1-BETA1**it); vw_hat = v_w[c]/(1-BETA2**it)
        mb_hat = m_b[c]/(1-BETA1**it); vb_hat = v_b[c]/(1-BETA2**it)

        all_weights[c] -= LR * mw_hat / (np.sqrt(vw_hat) + EPS)
        all_biases[c]  -= LR * mb_hat / (np.sqrt(vb_hat) + EPS)

    train_predictions = classify(X_train, all_weights, all_biases)
    test_predictions  = classify(X_test,  all_weights, all_biases)
    train_acc   = accuracy_score(y_train.astype(int), train_predictions)
    test_acc    = accuracy_score(y_test.astype(int),  test_predictions)

    cost_history.append(loss)
    train_acc_history.append(train_acc)
    test_acc_history.append(test_acc)

    print(f"Iter: {it:5d} | Cost: {loss:.7f} | "
          f"Acc train: {train_acc:.7f} | Acc test: {test_acc:.7f}")

print("\n" + "="*50)
print(f"Final train accuracy : {train_acc_history[-1]:.4f}")
print(f"Final test  accuracy : {test_acc_history[-1]:.4f}")
print("="*50)

# Merged plot
iters = np.arange(1, TOTAL_ITERS + 1)
fig, ax1 = plt.subplots(figsize=(10, 5))

ax1.set_xlabel("Iteration", fontsize=14)
ax1.set_ylabel("Margin Loss", fontsize=14, color="tab:red")
ax1.plot(iters, cost_history, color="tab:red", linewidth=2.5, label="Loss")
ax1.tick_params(axis="y", labelcolor="tab:red")

ax2 = ax1.twinx()
ax2.set_ylabel("Accuracy", fontsize=14)
ax2.plot(iters, train_acc_history,
         color="tab:blue",
         linewidth=2.5,
         linestyle="--",
         label="Train Acc")
ax2.plot(iters, test_acc_history,
         color="tab:green",
         linewidth=2.5,
         linestyle="-",
         label="Test Acc")
ax2.set_ylim(0, 1.05)

lines1, labels1 = ax1.get_legend_handles_labels()
lines2, labels2 = ax2.get_legend_handles_labels()
ax2.legend(lines1+lines2, labels1+labels2, loc="center right", fontsize=12)

plt.title("Qiskit Multiclass Margin Classifier -- Iris Dataset", fontsize=15)
plt.tight_layout()
plt.savefig("training_curves.png", dpi=150)