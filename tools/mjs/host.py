"""The scheduler client belongs on the submitting host, never in a job."""
import os


def inside_job():
    return bool(os.environ.get('MJS_NODE') or os.environ.get('MJS_JOB_ID'))


def require_caller(command):
    if inside_job():
        raise ValueError('MJS jobs cannot submit or wait for child jobs; run ' + command +
                         ' on the submitting host (host caller -> MJS preparation -> portable children)')
