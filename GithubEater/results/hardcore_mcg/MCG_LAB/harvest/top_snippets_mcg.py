# -*- coding: utf-8 -*-
"""HARDCORE_EAT hasadı — en yüksek puanlı gerçek multiclient/anticheat kodları.
Kaynak repo atıfı yorum satırında (gh_hardcore.py üretimi)"""

# --------------------------------------------------------------------
# KAYNAK: github.com/c2xorc4/argus (puan 1000.0)
def _scan_ioctl_switch_cases(text, file_path):
    out = []
    for m in _IOCTL_SWITCH_RE.finditer(text):
        brace_pos = text.find("{", m.end())
        if brace_pos == -1:
            continue
        depth, i = 1, brace_pos + 1
        while i < len(text) and depth > 0:
            c = text[i]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
            i += 1
        switch_body = text[brace_pos + 1: i - 1]
        body_offset = brace_pos + 1
        for cm in _IOCTL_CASE_RE.finditer(switch_body):
            try:
                code = _parse_ioctl_int(cm.group(1)) & 0xFFFFFFFF
            except Exception:
                continue
            if not _looks_like_ioctl_constant(code):
                continue
            abs_pos = body_offset + cm.start()
            line = text[:abs_pos].count("\n") + 1
            ctx = t

# --------------------------------------------------------------------
# KAYNAK: github.com/c2xorc4/argus (puan 1000.0)
def _scan_ctl_code_macros(text, file_path):
    out = []
    for m in _CTL_CODE_RE.finditer(text):
        dev_raw, fn_raw, meth_raw, acc_raw = (m.group(i) for i in range(1, 5))
        try:
            dev = (_CTL_CODE_DEVICE_VALS.get(dev_raw)
                   if dev_raw.startswith("FILE_") else _parse_ioctl_int(dev_raw))
            if dev is None:
                continue
            fn = _parse_ioctl_int(fn_raw)
            meth = (_CTL_CODE_METHOD_VALS.get(meth_raw)
                    if meth_raw.startswith("METHOD_") else _parse_ioctl_int(meth_raw))
            if meth is None:
                continue
            acc = (_CTL_CODE_ACCESS_VALS.get(acc_raw)
                   if acc_raw.startswith("FILE_") else _parse_ioctl_int(acc_raw))
            if acc is None:
                continue
        except Exception:
            continue
        code = ((dev << 16) | (acc << 14) | (

# --------------------------------------------------------------------
# KAYNAK: github.com/c2xorc4/argus (puan 1000.0)
def _scan_ioctl_bindings(text, file_path):
    out = []
    for m in _IOCTL_CMP_RE.finditer(text):
        try:
            code = _parse_ioctl_int(m.group(1)) & 0xFFFFFFFF
        except Exception:
            continue
        line = text[:m.start()].count("\n") + 1
        out.append(IoctlBinding(code=code,
                                matched_text=text[max(0, m.start()-30):m.end()+80].strip(),
                                file=file_path, line=line))
    for m in _IOCTL_DIC_RE.finditer(text):
        try:
            code = _parse_ioctl_int(m.group(1)) & 0xFFFFFFFF
        except Exception:
            continue
        line = text[:m.start()].count("\n") + 1
        out.append(IoctlBinding(code=code,
                                matched_text=text[max(0, m.start()-30):m.end()+60].strip(),
                                file=file_path, line=line))
    out.extend(_scan_ioctl_swi

# --------------------------------------------------------------------
# KAYNAK: github.com/c2xorc4/argus (puan 1000.0)
def _scan_py_poc_bindings(text, file_path):
    ioctls, devices = [], []
    for m in _PY_DEVICE_PATH_RE.finditer(text):
        name = m.group(1) or m.group(2) or ""
        if name:
            devices.append(name)
    seen = set()
    for m in _PY_CONST_RE.finditer(text):
        try:
            code = _parse_ioctl_int(m.group(2)) & 0xFFFFFFFF
        except Exception:
            continue
        if not _looks_like_ioctl_constant(code) or code in seen:
            continue
        seen.add(code)
        line = text[:m.start()].count("\n") + 1
        ioctls.append(IoctlBinding(code=code, matched_text=m.group(0).strip(),
                                   file=file_path, line=line))
    for m in _PY_DIC_RE.finditer(text):
        try:
            code = _parse_ioctl_int(m.group(1)) & 0xFFFFFFFF
        except Exception:
            continue
        if not _looks_like_ioctl_constant(c

# --------------------------------------------------------------------
# KAYNAK: github.com/c2xorc4/argus (puan 1000.0)
def mlil_basic_block_at(function, addr: int):
    """Return the MLIL basic block whose instructions include `addr`,
    or None.

    Walks each block's instructions and returns the block containing
    an instruction whose address equals `addr`. Tolerant of either
    `Function` or `MediumLevelILFunction` inputs.

    Earlier revisions used `block.instruction_range` to compute an
    [inst_start_addr, inst_end_addr] span and short-circuit on
    range membership. That fast-path is unsafe: MLIL instructions
    within a basic block need not be address-monotonic (compilers
    can interleave bytecode addresses across blocks for hot/cold
    splitting, exception unwinders, or COMDAT-folded calls), so the
    range check can either (a) falsely match an addr that's
    physically inside one block's [first_addr, last_addr] span but
    actually belongs to a different block whose instructions

# --------------------------------------------------------------------
# KAYNAK: github.com/c2xorc4/argus (puan 1000.0)
def _block_dominators(block) -> list:
    """Return the dominator chain for `block` (block + ancestors).

    Tolerant of API differences across Binja versions. Returns an
    empty list if dominator info is unavailable — caller should treat
    that as "cannot determine dominance."
    """
    if block is None:
        return []
    chain: list = []
    seen: set[int] = set()
    cur = block
    while cur is not None:
        bid = id(cur)
        if bid in seen:
            break
        seen.add(bid)
        chain.append(cur)
        # `dominator` (singular, immediate dominator) or fall back to
        # walking `dominators` set
        idom = getattr(cur, "immediate_dominator", None)
        if idom is None or idom is cur:
            break
        cur = idom
    return chain


def block_dominates(dom_block, sub_block) -> bool:
    """True if `dom_block` dominates `sub_block` in its

# --------------------------------------------------------------------
# KAYNAK: github.com/arasuaswin/cloudcrucible (puan 980.5)
def ensure_sandbox_running():
    """
    Check if sandbox EC2 is running, start it if stopped.
    """
    try:
        response = ec2.describe_instances(InstanceIds=[SANDBOX_INSTANCE_ID])
        instance_state = response['Reservations'][0]['Instances'][0]['State']['Name']
        
        if instance_state == 'stopped':
            logger.info("Sandbox instance is stopped, starting...")
            ec2.start_instances(InstanceIds=[SANDBOX_INSTANCE_ID])
            
            # Wait for instance to be running (max 2 minutes)
            waiter = ec2.get_waiter('instance_running')
            waiter.wait(
                InstanceIds=[SANDBOX_INSTANCE_ID],
                WaiterConfig={'Delay': 10, 'MaxAttempts': 12}
            )
            logger.info("Sandbox instance started successfully")
            
            # Additional wait for SSM agent to initialize
            import ti

# --------------------------------------------------------------------
# KAYNAK: github.com/arasuaswin/cloudcrucible (puan 980.5)
def trigger_sandbox_analysis(bucket: str, key: str) -> str:
    """
    Trigger analysis on the sandbox EC2 via SSM.
    
    Returns:
        SSM command ID for tracking
    """
    try:
        # Use custom SSM document if available
        if SSM_DOCUMENT_NAME and SSM_DOCUMENT_NAME != 'AWS-RunShellScript':
            response = ssm.send_command(
                InstanceIds=[SANDBOX_INSTANCE_ID],
                DocumentName=SSM_DOCUMENT_NAME,
                Parameters={
                    'S3Bucket': [bucket],
                    'S3Key': [key],
                    'ReportBucket': [REPORTS_BUCKET]
                },
                TimeoutSeconds=300,
                Comment=f"CloudCrucible analysis: {key}"
            )
        else:
            # Fallback to AWS-RunShellScript
            command = f"""
cd /opt/sandbox
python3 agent.py --bucket '{bucket}' --key '{key}' --report-b

# --------------------------------------------------------------------
# KAYNAK: github.com/arasuaswin/cloudcrucible (puan 980.5)
def check_duplicate(file_hash: str) -> dict:
    """
    Check for duplicate submissions using DynamoDB or S3 metadata.
    Returns existing report if file was already analyzed.
    """
    result = {
        'is_duplicate': False,
        'existing_report': None,
        'previous_analysis_time': None
    }
    
    try:
        # Check DynamoDB for previous analysis
        dynamodb_table = os.environ.get('ANALYSIS_TABLE', '')
        if dynamodb_table:
            dynamodb = boto3.resource('dynamodb')
            table = dynamodb.Table(dynamodb_table)
            response = table.get_item(Key={'sha256': file_hash})
            
            if 'Item' in response:
                result['is_duplicate'] = True
                result['existing_report'] = response['Item'].get('report_key')
                result['previous_analysis_time'] = response['Item'].get('analysis_time')

